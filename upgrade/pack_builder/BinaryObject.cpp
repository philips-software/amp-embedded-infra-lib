#include "upgrade/pack_builder/BinaryObject.hpp"
#include "infra/stream/StdStringInputStream.hpp"
#include <algorithm>

namespace
{
    bool StringHasNonSpaces(const std::string_view string)
    {
        return !std::all_of(string.begin(), string.end(), [](auto c)
            {
                return std::isspace(c);
            });
    }

    // True when the [offset, offset + size) range lies entirely inside a buffer
    // of bufferSize bytes. Computed in 64 bits so a wrapping 32-bit sum cannot
    // smuggle an out-of-range offset past the check.
    bool RangeWithinBuffer(uint32_t offset, uint32_t size, std::size_t bufferSize)
    {
        return static_cast<uint64_t>(offset) + size <= bufferSize;
    }
}

namespace application
{
    LineException::LineException(const std::string& prependMessage, const std::string& file, int line)
        : runtime_error(prependMessage + " in file " + file + " at line " + std::to_string(line))
    {}

    IncorrectCrcException::IncorrectCrcException(const std::string& file, int line)
        : LineException("Incorrect CRC", file, line)
    {}

    NoEndOfFileException::NoEndOfFileException(const std::string& file, int line)
        : LineException("No end of file found", file, line)
    {}

    DataAfterEndOfFileException::DataAfterEndOfFileException(const std::string& file, int line)
        : LineException("Data found after end of file", file, line)
    {}

    UnknownRecordException::UnknownRecordException(const std::string& file, int line)
        : LineException("Unknown record", file, line)
    {}

    RecordTooShortException::RecordTooShortException(const std::string& file, int line)
        : LineException("Record too short", file, line)
    {}

    RecordTooLongException::RecordTooLongException(const std::string& file, int line)
        : LineException("Record too long", file, line)
    {}

    InvalidElfException::InvalidElfException(const std::string& file)
        : runtime_error("Invalid ELF file " + file)
    {}

    void BinaryObject::AddHex(const std::vector<std::string>& data, uint32_t offset, const std::string& fileName)
    {
        linearAddress = 0;
        endOfFile = false;
        this->offset = offset;

        int lineNumber = 0;
        for (const auto& line : data)
        {
            ++lineNumber;
            if (!line.empty())
                AddLine(line, fileName, lineNumber);
        }

        if (!endOfFile)
            throw NoEndOfFileException(fileName, lineNumber);
    }

    void BinaryObject::AddElf(const std::vector<uint8_t>& data, uint32_t offset, const std::string& fileName)
    {
        if (data.size() < sizeof(elf_header_t))
            throw InvalidElfException(fileName);

        const elf_header_t* header = reinterpret_cast<const elf_header_t*>(&data[0]);

        for (uint32_t i = 0; i != header->program_header_entry_count; ++i)
        {
            uint64_t programHeaderOffset = static_cast<uint64_t>(header->program_header_offset) + static_cast<uint64_t>(header->program_header_entry_size) * i;
            if (programHeaderOffset + sizeof(elf_program_header_t) > data.size())
                throw InvalidElfException(fileName);

            const elf_program_header_t* programHeader = reinterpret_cast<const elf_program_header_t*>(&data[programHeaderOffset]);

            if (programHeader->data_size_in_file == 0 || programHeader->type != 0x1)
                continue;

            if (!RangeWithinBuffer(programHeader->data_offset, programHeader->data_size_in_file, data.size()))
                throw InvalidElfException(fileName);

            std::vector<uint8_t> programData(std::next(std::begin(data), programHeader->data_offset), std::next(std::begin(data), programHeader->data_offset + programHeader->data_size_in_file));

            // quick and dirty fix to solve segment offset miscommunication in elf file
            if (programHeader->data_offset == 0x0 && (programHeader->flags & 0x1) == 1)
            {
                for (uint32_t j = 0; j != header->section_header_entry_count; ++j)
                {
                    uint64_t sectionHeaderOffset = static_cast<uint64_t>(header->section_header_offset) + static_cast<uint64_t>(header->section_header_entry_size) * j;
                    if (sectionHeaderOffset + sizeof(elf_section_header_t) > data.size())
                        throw InvalidElfException(fileName);

                    const elf_section_header_t* sectionHeader = reinterpret_cast<const elf_section_header_t*>(&data[sectionHeaderOffset]);
                    if (SectionName(data, sectionHeader->name, fileName) == ".isr_vector")
                    {
                        // programHeader->data_size_in_file is used as the end offset here, not a size.
                        if (sectionHeader->data_offset > programHeader->data_size_in_file || programHeader->data_size_in_file > data.size())
                            throw InvalidElfException(fileName);
                        programData.assign(std::next(std::begin(data), sectionHeader->data_offset), std::next(std::begin(data), programHeader->data_size_in_file));
                    }
                }
            }

            for (auto byte : programData)
            {
                memory.Insert(byte, offset);
                ++offset;
            }
        }
    }

    void BinaryObject::AddBinary(const std::vector<uint8_t>& data, uint32_t offset, const std::string& fileName)
    {
        for (auto byte : data)
        {
            memory.Insert(byte, offset);
            ++offset;
        }
    }

    const SparseVector<uint8_t>& BinaryObject::Memory() const
    {
        return memory;
    }

    std::string BinaryObject::SectionName(const std::vector<uint8_t>& data, const uint32_t sectionNameOffset, const std::string& fileName)
    {
        const elf_header_t* header = reinterpret_cast<const elf_header_t*>(&data[0]);
        uint64_t stringSectionOffset = static_cast<uint64_t>(header->section_header_offset) + static_cast<uint64_t>(header->section_header_entry_size) * header->string_table_index;
        if (stringSectionOffset + sizeof(elf_section_header_t) > data.size())
            throw InvalidElfException(fileName);

        const elf_section_header_t* stringSectionHeader = reinterpret_cast<const elf_section_header_t*>(&data[stringSectionOffset]);
        if (!RangeWithinBuffer(stringSectionHeader->data_offset, stringSectionHeader->data_size_in_file, data.size()))
            throw InvalidElfException(fileName);

        uint64_t stringTableEnd = static_cast<uint64_t>(stringSectionHeader->data_offset) + stringSectionHeader->data_size_in_file;
        uint64_t stringOffset = static_cast<uint64_t>(stringSectionHeader->data_offset) + sectionNameOffset;
        if (stringOffset >= stringTableEnd)
            throw InvalidElfException(fileName);

        // The name must be NUL-terminated inside the string table; an unterminated
        // name would otherwise read past the table (and past the file) unbounded.
        const char* name = reinterpret_cast<const char*>(&data[stringOffset]);
        std::size_t maxLength = static_cast<std::size_t>(stringTableEnd - stringOffset);
        std::size_t length = 0;
        while (length < maxLength && name[length] != '\0')
            ++length;
        if (length == maxLength)
            throw InvalidElfException(fileName);

        return std::string(name, length);
    }

    void BinaryObject::AddLine(const std::string& line, const std::string& fileName, int lineNumber)
    {
        VerifyNotEndOfFile(fileName, lineNumber);

        LineContents lineContents(line, fileName, lineNumber);
        switch (lineContents.recordType)
        {
            case 0:
                InsertLineContents(lineContents);
                break;
            case 1:
                endOfFile = true;
                break;
            case 2:
                linearAddress = (lineContents.data[0] * 256 + lineContents.data[1]) << 4;
                break;
            case 3:
                // Ignore Start Segment Address because in hex file, the entrypoint of the program is not interesting
                break;
            case 4:
                assert(lineContents.data.size() == 2);
                linearAddress = (lineContents.data[0] * 256 + lineContents.data[1]) << 16;
                break;
            case 5:
                // Ignore Start Linear Address because in hex file, the entrypoint of the program is not interesting
                break;
            default:
                throw UnknownRecordException(fileName, lineNumber);
        }
    }

    void BinaryObject::VerifyNotEndOfFile(const std::string& fileName, int lineNumber) const
    {
        if (endOfFile)
            throw DataAfterEndOfFileException(fileName, lineNumber);
    }

    void BinaryObject::InsertLineContents(const LineContents& lineContents)
    {
        for (std::size_t i = 0; i != lineContents.data.size(); ++i)
            memory.Insert(lineContents.data[i], linearAddress + offset + lineContents.address + i);
    }

    BinaryObject::LineContents::LineContents(const std::string& line, const std::string& fileName, int lineNumber)
    {
        infra::StdStringInputStream stream(line, infra::softFail);

        char colon;
        stream >> colon;

        uint8_t size = 0;
        stream >> infra::hex >> infra::Width(2, '0') >> size >> infra::Width(4, '0') >> address >> infra::Width(2, '0') >> recordType;
        uint8_t sum = static_cast<uint8_t>(size + static_cast<uint8_t>(address) + static_cast<uint8_t>(address >> 8) + recordType);

        if (stream.Failed())
            throw RecordTooShortException(fileName, lineNumber);

        for (std::size_t i = 0; i != size; ++i)
        {
            uint8_t byte = 0;
            stream >> infra::hex >> infra::Width(2) >> byte;
            sum += byte;
            data.push_back(byte);
        }

        uint8_t checksum = 0;
        stream >> infra::hex >> infra::Width(2) >> checksum;
        sum += checksum;

        if (stream.Failed())
            throw RecordTooShortException(fileName, lineNumber);
        if (sum != 0)
            throw IncorrectCrcException(fileName, lineNumber);

        if (!stream.Empty() && StringHasNonSpaces(std::string_view(line).substr(line.size() - stream.Available())))
            throw RecordTooLongException(fileName, lineNumber);
    }
}
