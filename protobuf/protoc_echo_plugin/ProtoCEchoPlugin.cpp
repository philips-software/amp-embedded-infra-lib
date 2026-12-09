#include "protobuf/protoc_echo_plugin/ProtoCEchoPlugin.hpp"
#include "generated/EchoAttributes.pb.h"
#include "google/protobuf/compiler/cpp/helpers.h"
#include "google/protobuf/compiler/plugin.h"
#include "google/protobuf/io/zero_copy_stream_impl.h"
#include "infra/syntax/ProtoFormatter.hpp"
#include <sstream>

namespace application
{
    namespace
    {
        class StorageTypeVisitor
            : public EchoFieldVisitor
        {
        public:
            explicit StorageTypeVisitor(std::string& result)
                : result(result)
            {}

            void VisitInt64(const EchoFieldInt64& field) override
            {
                result = "int64_t";
            }

            void VisitUint64(const EchoFieldUint64& field) override
            {
                result = "uint64_t";
            }

            void VisitInt32(const EchoFieldInt32& field) override
            {
                result = "int32_t";
            }

            void VisitFixed64(const EchoFieldFixed64& field) override
            {
                result = "uint64_t";
            }

            void VisitFixed32(const EchoFieldFixed32& field) override
            {
                result = "uint32_t";
            }

            void VisitBool(const EchoFieldBool& field) override
            {
                result = "bool";
            }

            void VisitString(const EchoFieldString& field) override
            {
                result = "infra::BoundedString::WithStorage<" + absl::StrCat(field.maxStringSize) + ">";
            }

            void VisitUnboundedString(const EchoFieldUnboundedString& field) override
            {
                result = "std::string";
            }

            void VisitEnum(const EchoFieldEnum& field) override
            {
                result = field.type->qualifiedDetailName;
            }

            void VisitSFixed64(const EchoFieldSFixed64& field) override
            {
                result = "int64_t";
            }

            void VisitSFixed32(const EchoFieldSFixed32& field) override
            {
                result = "int32_t";
            }

            void VisitMessage(const EchoFieldMessage& field) override
            {
                result = field.message->qualifiedDetailName;
            }

            void VisitBytes(const EchoFieldBytes& field) override
            {
                result = "infra::BoundedVector<uint8_t>::WithMaxSize<" + absl::StrCat(field.maxBytesSize) + ">";
            }

            void VisitUnboundedBytes(const EchoFieldUnboundedBytes& field) override
            {
                result = "std::vector<uint8_t>";
            }

            void VisitUint32(const EchoFieldUint32& field) override
            {
                result = "uint32_t";
            }

            void VisitRepeated(const EchoFieldRepeated& field) override
            {
                std::string r;
                StorageTypeVisitor visitor(r);
                field.type->Accept(visitor);
                result = "infra::BoundedVector<" + r + ">::WithMaxSize<" + absl::StrCat(field.maxArraySize) + ">";
            }

            void VisitUnboundedRepeated(const EchoFieldUnboundedRepeated& field) override
            {
                std::string r;
                StorageTypeVisitor visitor(r);
                field.type->Accept(visitor);
                result = "std::vector<" + r + ">";
            }

        protected:
            std::string& result;
        };

        class ReferenceStorageTypeVisitor
            : public StorageTypeVisitor
        {
        public:
            using StorageTypeVisitor::StorageTypeVisitor;

            void VisitString(const EchoFieldString& field) override
            {
                result = "infra::BoundedConstString";
            }

            void VisitMessage(const EchoFieldMessage& field) override
            {
                result = field.message->qualifiedDetailReferenceName;
            }

            void VisitBytes(const EchoFieldBytes& field) override
            {
                result = "infra::ConstByteRange";
            }

            void VisitEnum(const EchoFieldEnum& field) override
            {
                result = field.type->name;
            }

            void VisitRepeated(const EchoFieldRepeated& field) override
            {
                std::string r;
                ReferenceStorageTypeVisitor visitor(r);
                field.type->Accept(visitor);
                result = "infra::BoundedVector<" + r + ">::WithMaxSize<" + absl::StrCat(field.maxArraySize) + ">";
            }
        };

        class ReferenceDetailStorageTypeVisitor
            : public ReferenceStorageTypeVisitor
        {
        public:
            using ReferenceStorageTypeVisitor::ReferenceStorageTypeVisitor;

            void VisitMessage(const EchoFieldMessage& field) override
            {
                result = field.message->qualifiedDetailReferenceName;
            }

            void VisitEnum(const EchoFieldEnum& field) override
            {
                result = field.type->qualifiedDetailName;
            }

            void VisitRepeated(const EchoFieldRepeated& field) override
            {
                std::string r;
                ReferenceDetailStorageTypeVisitor visitor(r);
                field.type->Accept(visitor);
                result = "infra::BoundedVector<" + r + ">::WithMaxSize<" + absl::StrCat(field.maxArraySize) + ">";
            }
        };

        class ParameterTypeVisitor
            : public StorageTypeVisitor
        {
        public:
            using StorageTypeVisitor::StorageTypeVisitor;

            void VisitString(const EchoFieldString& field) override
            {
                result = "infra::BoundedConstString";
            }

            void VisitUnboundedString(const EchoFieldUnboundedString& field) override
            {
                result = "const std::string&";
            }

            void VisitMessage(const EchoFieldMessage& field) override
            {
                result = "const " + field.message->qualifiedName + "&";
            }

            void VisitBytes(const EchoFieldBytes& field) override
            {
                result = "infra::ConstByteRange";
            }

            void VisitUnboundedBytes(const EchoFieldUnboundedBytes& field) override
            {
                result = "infra::ConstByteRange";
            }

            void VisitEnum(const EchoFieldEnum& field) override
            {
                result = field.type->qualifiedDetailName;
            }

            void VisitRepeated(const EchoFieldRepeated& field) override
            {
                std::string r;
                StorageTypeVisitor visitor(r);
                field.type->Accept(visitor);
                result = "infra::MemoryRange<const " + r + ">";
            }

            void VisitUnboundedRepeated(const EchoFieldUnboundedRepeated& field) override
            {
                if (field.type->protoType == "services::ProtoBool")
                    result = "const std::vector<bool>&";
                else
                {
                    std::string r;
                    StorageTypeVisitor visitor(r);
                    field.type->Accept(visitor);
                    result = "infra::MemoryRange<const " + r + ">";
                }
            }
        };

        class ParameterDetailTypeVisitor
            : public ParameterTypeVisitor
        {
        public:
            using ParameterTypeVisitor::ParameterTypeVisitor;

            void VisitMessage(const EchoFieldMessage& field) override
            {
                result = "const " + field.message->qualifiedDetailName + "&";
            }
        };

        class ParameterReferenceTypeVisitor
            : public ParameterTypeVisitor
        {
        public:
            using ParameterTypeVisitor::ParameterTypeVisitor;

            void VisitMessage(const EchoFieldMessage& field) override
            {
                result = "const " + field.message->qualifiedDetailReferenceName + "&";
            }

            void VisitBytes(const EchoFieldBytes& field) override
            {
                result = "infra::ConstByteRange";
            }

            void VisitRepeated(const EchoFieldRepeated& field) override
            {
                std::string r;
                ReferenceDetailStorageTypeVisitor visitor(r);
                field.type->Accept(visitor);
                result = "infra::MemoryRange<const " + r + ">";
            }
        };

        class FieldNameVisitor
            : public EchoFieldVisitor
        {
        public:
            explicit FieldNameVisitor(std::string& result)
                : result(result)
            {}

            void VisitInt64(const EchoFieldInt64& field) override
            {
                result = field.name;
            }

            void VisitUint64(const EchoFieldUint64& field) override
            {
                result = field.name;
            }

            void VisitInt32(const EchoFieldInt32& field) override
            {
                result = field.name;
            }

            void VisitFixed64(const EchoFieldFixed64& field) override
            {
                result = field.name;
            }

            void VisitFixed32(const EchoFieldFixed32& field) override
            {
                result = field.name;
            }

            void VisitBool(const EchoFieldBool& field) override
            {
                result = field.name;
            }

            void VisitString(const EchoFieldString& field) override
            {
                result = field.name;
            }

            void VisitUnboundedString(const EchoFieldUnboundedString& field) override
            {
                result = field.name;
            }

            void VisitEnum(const EchoFieldEnum& field) override
            {
                result = field.name;
            }

            void VisitSFixed64(const EchoFieldSFixed64& field) override
            {
                result = field.name;
            }

            void VisitSFixed32(const EchoFieldSFixed32& field) override
            {
                result = field.name;
            }

            void VisitMessage(const EchoFieldMessage& field) override
            {
                result = field.name;
            }

            void VisitBytes(const EchoFieldBytes& field) override
            {
                result = field.name;
            }

            void VisitUnboundedBytes(const EchoFieldUnboundedBytes& field) override
            {
                result = field.name;
            }

            void VisitUint32(const EchoFieldUint32& field) override
            {
                result = field.name;
            }

        protected:
            std::string& result;
        };

        class DecayedReferenceVisitor
            : public FieldNameVisitor
        {
        public:
            using FieldNameVisitor::FieldNameVisitor;

            void VisitRepeated(const EchoFieldRepeated& field) override
            {
                result = "infra::MakeRange(" + field.name + ")";
            }

            void VisitUnboundedRepeated(const EchoFieldUnboundedRepeated& field) override
            {
                if (field.type->protoType == "services::ProtoBool")
                    result = field.name;
                else
                    result = "infra::MakeRange(" + field.name + ")";
            }
        };

        class DecayedVisitor
            : public DecayedReferenceVisitor
        {
        public:
            using DecayedReferenceVisitor::DecayedReferenceVisitor;

            void VisitBytes(const EchoFieldBytes& field) override
            {
                result = "infra::MakeRange(" + field.name + ")";
            }

            void VisitUnboundedBytes(const EchoFieldUnboundedBytes& field) override
            {
                result = "infra::MakeRange(" + field.name + ")";
            }
        };

        class InitializerVisitor
            : public FieldNameVisitor
        {
        public:
            using FieldNameVisitor::FieldNameVisitor;

            void VisitBytes(const EchoFieldBytes& field) override
            {
                result = field.name + ".begin(), " + field.name + ".end()";
            }

            void VisitUnboundedBytes(const EchoFieldUnboundedBytes& field) override
            {
                result = field.name + ".begin(), " + field.name + ".end()";
            }

            void VisitRepeated(const EchoFieldRepeated& field) override
            {
                result = field.name + ".begin(), " + field.name + ".end()";
            }

            void VisitUnboundedRepeated(const EchoFieldUnboundedRepeated& field) override
            {
                result = field.name + ".begin(), " + field.name + ".end()";
            }
        };
    }

    bool CppInfraCodeGenerator::Generate(const google::protobuf::FileDescriptor* file, const std::string& parameter,
        google::protobuf::compiler::GeneratorContext* generatorContext, std::string* error) const
    {
        try
        {
            std::string basename = google::protobuf::compiler::cpp::StripProto(file->name()) + ".pb";

            EchoGenerator headerGenerator(generatorContext, basename + ".hpp", file);
            headerGenerator.GenerateHeader();
            EchoGenerator sourceGenerator(generatorContext, basename + ".cpp", file);
            sourceGenerator.GenerateSource();
            TracingEchoGenerator tracingHeaderGenerator(generatorContext, "Tracing" + basename + ".hpp", file);
            tracingHeaderGenerator.GenerateHeader();
            TracingEchoGenerator tracingSourceGenerator(generatorContext, "Tracing" + basename + ".cpp", file);
            tracingSourceGenerator.GenerateSource();

            return true;
        }
        catch (UnsupportedFieldType& exception)
        {
            *error = "Unsupported field type " + absl::StrCat(exception.type) + " of field " + exception.fieldName;
            return false;
        }
        catch (UnspecifiedStringSize& exception)
        {
            *error = "Field " + exception.fieldName + " needs a string_size specifying its maximum number of characters";
            return false;
        }
        catch (UnspecifiedBytesSize& exception)
        {
            *error = "Field " + exception.fieldName + " needs a bytes_size specifying its maximum number of bytes";
            return false;
        }
        catch (UnspecifiedArraySize& exception)
        {
            *error = "Field " + exception.fieldName + " needs an array_size specifying its maximum number of elements";
            return false;
        }
        catch (UnspecifiedServiceId& exception)
        {
            *error = "Field " + exception.service + " needs a service_id specifying its id";
            return false;
        }
        catch (UnspecifiedMethodId& exception)
        {
            *error = "Field " + exception.service + "." + exception.method + " needs a method_id specifying its id";
            return false;
        }
        catch (MessageNotFound& exception)
        {
            *error = "Message " + exception.name + " was used before having been fully defined";
            return false;
        }
        catch (EnumNotFound& exception)
        {
            *error = "Enum " + exception.name + " was used before having been fully defined";
            return false;
        }
    }

    uint64_t CppInfraCodeGenerator::GetSupportedFeatures() const
    {
        return FEATURE_PROTO3_OPTIONAL;
    }

    EnumGenerator::EnumGenerator(const std::shared_ptr<const EchoEnum>& enum_)
        : enum_(enum_)
    {}

    void EnumGenerator::Run(Entities& formatter)
    {
        formatter.Add(std::make_shared<EnumDeclaration>(enum_->name, enum_->members));
    }

    MessageEnumGenerator::MessageEnumGenerator(const std::shared_ptr<const EchoMessage>& message)
        : message(message)
    {}

    void MessageEnumGenerator::Run(Entities& formatter)
    {
        if (!message->nestedEnums.empty())
        {
            auto enumNamespace = std::make_shared<Namespace>("detail");

            for (auto& nestedEnum : message->nestedEnums)
                enumNamespace->Add(std::make_shared<EnumDeclaration>(message->name + nestedEnum->name, nestedEnum->members));

            formatter.Add(enumNamespace);
        }
    }

    MessageTypeMapGenerator::MessageTypeMapGenerator(const std::shared_ptr<const EchoMessage>& message, const std::string& prefix)
        : message(message)
        , prefix(prefix)
    {}

    void MessageTypeMapGenerator::Run(Entities& formatter) const
    {
        auto typeMapNamespace = std::make_shared<Namespace>("detail");

        auto typeMapDeclaration = std::make_shared<StructTemplateForwardDeclaration>(MessageName() + "TypeMap");
        typeMapDeclaration->TemplateParameter("std::size_t fieldIndex");
        typeMapNamespace->Add(typeMapDeclaration);

        for (auto& field : message->fields)
        {
            auto typeMapSpecialization = std::make_shared<StructTemplateSpecialization>(MessageName() + "TypeMap");
            typeMapSpecialization->TemplateSpecialization(absl::StrCat(std::distance(message->fields.data(), &field)));
            AddTypeMapProtoType(*field, *typeMapSpecialization);
            AddTypeMapType(*field, *typeMapSpecialization);
            AddTypeMapDecayedType(*field, *typeMapSpecialization);
            AddTypeMapFieldNumber(*field, *typeMapSpecialization);
            typeMapNamespace->Add(typeMapSpecialization);
        }

        formatter.Add(typeMapNamespace);
    }

    void MessageTypeMapGenerator::AddTypeMapProtoType(const EchoField& field, Entities& entities) const
    {
        entities.Add(std::make_shared<Using>("ProtoType", field.protoType));
    }

    void MessageTypeMapGenerator::AddTypeMapType(const EchoField& field, Entities& entities) const
    {
        std::string result;
        StorageTypeVisitor visitor(result);
        field.Accept(visitor);
        entities.Add(std::make_shared<Using>("Type", result));
    }

    void MessageTypeMapGenerator::AddTypeMapDecayedType(const EchoField& field, Entities& entities) const
    {
        std::string result;
        ParameterDetailTypeVisitor visitor(result);
        field.Accept(visitor);
        entities.Add(std::make_shared<Using>("DecayedType", result));
    }

    void MessageTypeMapGenerator::AddTypeMapFieldNumber(const EchoField& field, Entities& entities) const
    {
        entities.Add(std::make_shared<DataMember>("fieldNumber", "static const uint32_t", absl::StrCat(field.number)));
    }

    std::string MessageTypeMapGenerator::MessageName() const
    {
        return prefix + message->name + MessageSuffix();
    }

    std::string MessageTypeMapGenerator::MessageSuffix() const
    {
        return "";
    }

    void MessageReferenceTypeMapGenerator::AddTypeMapProtoType(const EchoField& field, Entities& entities) const
    {
        entities.Add(std::make_shared<Using>("ProtoType", field.protoReferenceType));
    }

    void MessageReferenceTypeMapGenerator::AddTypeMapType(const EchoField& field, Entities& entities) const
    {
        std::string result;
        ReferenceDetailStorageTypeVisitor visitor(result);
        field.Accept(visitor);
        entities.Add(std::make_shared<Using>("Type", result));
    }

    void MessageReferenceTypeMapGenerator::AddTypeMapDecayedType(const EchoField& field, Entities& entities) const
    {
        std::string result;
        ParameterReferenceTypeVisitor visitor(result);
        field.Accept(visitor);
        entities.Add(std::make_shared<Using>("DecayedType", result));
    }

    std::string MessageReferenceTypeMapGenerator::MessageSuffix() const
    {
        return "Reference";
    }

    MessageGenerator::MessageGenerator(const std::shared_ptr<const EchoMessage>& message, const std::string& prefix)
        : message(message)
        , prefix(prefix)
    {}

    void MessageGenerator::Run(Entities& formatter)
    {
        GenerateNestedMessages(formatter);
        GenerateTypeMap(formatter);
        GenerateClass(formatter);
        GenerateNestedMessageAliases();
        GenerateEnums();
        GenerateConstructors();
        GenerateFunctions();
        GenerateTypeMap();
        GenerateGetters();
        GenerateFieldDeclarations();
        GenerateFieldConstants();
        GenerateFieldSizes();
        GenerateMaxMessageSize();
    }

    void MessageGenerator::GenerateTypeMap(Entities& formatter)
    {
        MessageTypeMapGenerator typeMapGenerator(message, prefix);
        typeMapGenerator.Run(formatter);
    }

    void MessageGenerator::GenerateClass(Entities& formatter)
    {
        auto class_ = std::make_shared<Class>(ClassName());
        classFormatter = class_.get();
        formatter.Add(class_);
    }

    void MessageGenerator::GenerateConstructors()
    {
        auto constructors = std::make_shared<Access>("public");
        constructors->Add(std::make_shared<Constructor>(ClassName(), "", Constructor::cDefault));

        if (!message->fields.empty())
        {
            auto constructByMembers = std::make_shared<Constructor>(ClassName(), "", 0);
            std::string typeNameResult;
            ParameterTypeVisitor visitor(typeNameResult);
            std::string initializer;
            InitializerVisitor initializerVisitor(initializer);
            for (auto& field : message->fields)
            {
                field->Accept(visitor);
                constructByMembers->Parameter(typeNameResult + " " + field->name);
                field->Accept(initializerVisitor);
                constructByMembers->Initializer(field->name + "(" + initializer + ")");
            }
            constructors->Add(constructByMembers);
        }

        auto constructByProtoParser = std::make_shared<Constructor>(ClassName(), "Deserialize(parser);\n", 0);
        constructByProtoParser->Parameter("infra::ProtoParser& parser");
        constructors->Add(constructByProtoParser);
        classFormatter->Add(constructors);
    }

    void MessageGenerator::GenerateFunctions()
    {
        auto functions = std::make_shared<Access>("public");

        auto serialize = std::make_shared<Function>("Serialize", SerializerBody(), "void", Function::fConst);
        serialize->Parameter("infra::ProtoFormatter& formatter");
        functions->Add(serialize);

        auto deserialize = std::make_shared<Function>("Deserialize", DeserializerBody(), "void", 0);
        deserialize->Parameter("infra::ProtoParser& parser");
        functions->Add(deserialize);

        auto compareEqual = std::make_shared<Function>("operator==", CompareEqualBody(), "bool", Function::fConst);
        compareEqual->Parameter("const " + ClassName() + "& other");
        functions->Add(compareEqual);

        auto compareUnEqual = std::make_shared<Function>("operator!=", CompareUnEqualBody(), "bool", Function::fConst);
        compareUnEqual->Parameter("const " + ClassName() + "& other");
        functions->Add(compareUnEqual);

        classFormatter->Add(functions);
    }

    void MessageGenerator::GenerateTypeMap()
    {
        auto typeMap = std::make_shared<Access>("public");

        auto numberOfFields = std::make_shared<DataMember>("numberOfFields", "static const uint32_t", absl::StrCat(message->fields.size()));
        typeMap->Add(numberOfFields);
        auto protoTypeUsing = std::make_shared<UsingTemplate>("ProtoType", "typename " + TypeMapName() + "<fieldIndex>::ProtoType");
        protoTypeUsing->TemplateParameter("std::size_t fieldIndex");
        typeMap->Add(protoTypeUsing);
        auto typeUsing = std::make_shared<UsingTemplate>("Type", "typename " + TypeMapName() + "<fieldIndex>::Type");
        typeUsing->TemplateParameter("std::size_t fieldIndex");
        typeMap->Add(typeUsing);
        auto decayedTypeUsing = std::make_shared<UsingTemplate>("DecayedType", "typename " + TypeMapName() + "<fieldIndex>::DecayedType");
        decayedTypeUsing->TemplateParameter("std::size_t fieldIndex");
        typeMap->Add(decayedTypeUsing);
        auto fieldNumber = std::make_shared<DataMember>("fieldNumber", "template<std::size_t fieldIndex> static const uint32_t", TypeMapName() + "<fieldIndex>::fieldNumber");
        typeMap->Add(fieldNumber);

        classFormatter->Add(typeMap);
    }

    void MessageGenerator::GenerateGetters()
    {
        auto getters = std::make_shared<Access>("public");

        for (auto& field : message->fields)
        {
            auto index = std::distance(message->fields.data(), &field);
            auto functionGet = std::make_shared<Function>("Get", "return " + field->name + ";\n", ClassName() + "::Type<" + absl::StrCat(index) + ">&", 0);
            functionGet->Parameter("std::integral_constant<uint32_t, " + absl::StrCat(index) + ">");
            getters->Add(functionGet);
            auto functionConstGet = std::make_shared<Function>("Get", "return " + field->name + ";\n", "const " + ClassName() + "::Type<" + absl::StrCat(index) + ">&", Function::fConst);
            functionConstGet->Parameter("std::integral_constant<uint32_t, " + absl::StrCat(index) + ">");
            getters->Add(functionConstGet);
            std::string result;
            DecayedVisitor visitor(result);
            field->Accept(visitor);
            auto functionConstGetDecayed = std::make_shared<Function>("GetDecayed", "return " + result + ";\n", ClassName() + "::DecayedType<" + absl::StrCat(index) + ">", Function::fConst);
            functionConstGetDecayed->Parameter("std::integral_constant<uint32_t, " + absl::StrCat(index) + ">");
            getters->Add(functionConstGetDecayed);
        }

        classFormatter->Add(getters);
    }

    void MessageGenerator::GenerateNestedMessageAliases()
    {
        if (!message->nestedMessages.empty())
        {
            auto aliases = std::make_shared<Access>("public");

            for (auto& nestedMessage : message->nestedMessages)
                aliases->Add(std::make_shared<Using>(nestedMessage->name + MessageSuffix(), nestedMessage->qualifiedDetailName + MessageSuffix()));

            classFormatter->Add(aliases);
        }
    }

    void MessageGenerator::GenerateEnums()
    {
        if (!message->nestedEnums.empty())
        {
            auto aliases = std::make_shared<Access>("public");

            for (auto& nestedEnum : message->nestedEnums)
                aliases->Add(std::make_shared<Using>(nestedEnum->name, ReferencedEnumPrefix() + nestedEnum->name));

            classFormatter->Add(aliases);
        }
    }

    void MessageGenerator::GenerateNestedMessages(Entities& formatter)
    {
        if (!message->nestedMessages.empty())
        {
            auto nestedMessages = std::make_shared<Namespace>("detail");

            for (auto& nestedMessage : message->nestedMessages)
                MessageGenerator(nestedMessage, ClassName()).Run(*nestedMessages);

            formatter.Add(nestedMessages);
        }
    }

    void MessageGenerator::GenerateFieldDeclarations()
    {
        if (!message->fields.empty())
        {
            auto fields = std::make_shared<Access>("public");

            std::string result;
            StorageTypeVisitor visitor(result);
            for (auto& field : message->fields)
            {
                field->Accept(visitor);
                fields->Add(std::make_shared<DataMember>(field->name, result, "{}"));
            }

            classFormatter->Add(fields);
        }
    }

    void MessageGenerator::GenerateFieldConstants()
    {
        if (!message->fields.empty())
        {
            auto fields = std::make_shared<Access>("public");

            for (auto& field : message->fields)
                fields->Add(std::make_shared<DataMember>(field->constantName, "static const uint32_t", absl::StrCat(field->number)));

            classFormatter->Add(fields);
        }
    }

    void MessageGenerator::GenerateFieldSizes()
    {
        class FieldSizeVisitor
            : public EchoFieldVisitor
        {
        public:
            explicit FieldSizeVisitor(bool& added, Entities& entities)
                : added(added)
                , entities(entities)
            {}

            void VisitInt64(const EchoFieldInt64& field) override
            {}

            void VisitUint64(const EchoFieldUint64& field) override
            {}

            void VisitInt32(const EchoFieldInt32& field) override
            {}

            void VisitFixed64(const EchoFieldFixed64& field) override
            {}

            void VisitFixed32(const EchoFieldFixed32& field) override
            {}

            void VisitBool(const EchoFieldBool& field) override
            {}

            void VisitString(const EchoFieldString& field) override
            {
                added = true;
                entities.Add(std::make_shared<DataMember>(field.name + "Size", "static constexpr uint32_t", absl::StrCat(field.maxStringSize)));
            }

            void VisitUnboundedString(const EchoFieldUnboundedString& field) override
            {}

            void VisitEnum(const EchoFieldEnum& field) override
            {}

            void VisitSFixed64(const EchoFieldSFixed64& field) override
            {}

            void VisitSFixed32(const EchoFieldSFixed32& field) override
            {}

            void VisitMessage(const EchoFieldMessage& field) override
            {}

            void VisitBytes(const EchoFieldBytes& field) override
            {
                added = true;
                entities.Add(std::make_shared<DataMember>(field.name + "Size", "static constexpr uint32_t", absl::StrCat(field.maxBytesSize)));
            }

            void VisitUnboundedBytes(const EchoFieldUnboundedBytes& field) override
            {}

            void VisitUint32(const EchoFieldUint32& field) override
            {}

            void VisitRepeated(const EchoFieldRepeated& field) override
            {
                added = true;
                entities.Add(std::make_shared<DataMember>(field.name + "Size", "static constexpr uint32_t", absl::StrCat(field.maxArraySize)));
            }

            void VisitUnboundedRepeated(const EchoFieldUnboundedRepeated& field) override
            {}

        private:
            bool& added;
            Entities& entities;
        };

        auto fields = std::make_shared<Access>("public");
        bool added = false;

        for (auto& field : message->fields)
        {
            FieldSizeVisitor visitor(added, *fields);
            field->Accept(visitor);
        }

        if (added)
            classFormatter->Add(fields);
    }

    void MessageGenerator::GenerateMaxMessageSize()
    {
        if (message->MaxMessageSize() != std::nullopt)
        {
            auto fields = std::make_shared<Access>("public");
            fields->Add(std::make_shared<DataMember>("maxMessageSize", "static const uint32_t", absl::StrCat(*message->MaxMessageSize())));
            classFormatter->Add(fields);
        }
    }

    std::string MessageGenerator::SerializerBody()
    {
        std::ostringstream result;
        {
            google::protobuf::io::OstreamOutputStream stream(&result);
            google::protobuf::io::Printer printer(&stream, '$', nullptr);

            for (auto& field : message->fields)
                printer.Print("SerializeField($type$(), formatter, $name$, $constant$);\n", "type", field->protoType, "name", field->name, "constant", field->constantName);
        }

        return result.str();
    }

    std::string MessageGenerator::DeserializerBody()
    {
        std::ostringstream result;
        {
            google::protobuf::io::OstreamOutputStream stream(&result);
            google::protobuf::io::Printer printer(&stream, '$', nullptr);

            printer.Print(R"(while (!parser.Empty())
{
    infra::ProtoParser::Field field = parser.GetField();

)");
            if (!message->fields.empty())
            {
                printer.Print(R"(    switch (field.second)
    {
)");

                printer.Indent();
                printer.Indent();

                for (auto& field : message->fields)
                    printer.Print(R"(case $constant$:
    DeserializeField($type$(), parser, field.first, $name$);
    break;
)",
                        "constant", field->constantName, "type", field->protoType, "name", field->name);

                printer.Outdent();
                printer.Outdent();

                printer.Print(R"(        default:
            if (std::holds_alternative<infra::ProtoLengthDelimited>(field.first))
                std::get<infra::ProtoLengthDelimited>(field.first).SkipEverything();
            break;
    }
}
)");
            }
            else
                printer.Print(R"(    if (std::holds_alternative<infra::ProtoLengthDelimited>(field.first))
        std::get<infra::ProtoLengthDelimited>(field.first).SkipEverything();
}
)");
        }

        return result.str();
    }

    std::string MessageGenerator::CompareEqualBody() const
    {
        std::ostringstream result;
        {
            google::protobuf::io::OstreamOutputStream stream(&result);
            google::protobuf::io::Printer printer(&stream, '$', nullptr);

            printer.Print("return true");

            printer.Indent();
            for (auto& field : message->fields)
                printer.Print("\n&& $name$ == other.$name$", "name", field->name);
            printer.Outdent();

            printer.Print(";\n");
        }

        return result.str();
    }

    std::string MessageGenerator::CompareUnEqualBody() const
    {
        std::ostringstream result;
        {
            google::protobuf::io::OstreamOutputStream stream(&result);
            google::protobuf::io::Printer printer(&stream, '$', nullptr);

            printer.Print("return !(*this == other);\n");
        }

        return result.str();
    }

    std::string MessageGenerator::ClassName() const
    {
        return prefix + message->name;
    }

    std::string MessageGenerator::ReferencedName() const
    {
        return ClassName();
    }

    std::string MessageGenerator::MessageSuffix() const
    {
        return "";
    }

    std::string MessageGenerator::TypeMapName() const
    {
        return "detail::" + ClassName() + "TypeMap";
    }

    std::string MessageGenerator::ReferencedEnumPrefix() const
    {
        return "detail::" + prefix + message->name;
    }

    void MessageReferenceGenerator::GenerateTypeMap(Entities& formatter)
    {
        MessageReferenceTypeMapGenerator typeMapGenerator(message, prefix);
        typeMapGenerator.Run(formatter);
    }

    void MessageReferenceGenerator::GenerateConstructors()
    {
        auto constructors = std::make_shared<Access>("public");
        constructors->Add(std::make_shared<Constructor>(ClassName(), "", Constructor::cDefault));

        if (!message->fields.empty())
        {
            auto constructByMembers = std::make_shared<Constructor>(ClassName(), "", 0);
            std::string result;
            ParameterReferenceTypeVisitor visitor(result);
            std::string initializer;
            InitializerVisitor initializerVisitor(initializer);
            for (auto& field : message->fields)
            {
                field->Accept(visitor);
                field->Accept(initializerVisitor);
                constructByMembers->Parameter(result + " " + field->name);
                constructByMembers->Initializer(field->name + "(" + initializer + ")");
            }
            constructors->Add(constructByMembers);
        }

        auto constructByProtoParser = std::make_shared<Constructor>(ClassName(), "Deserialize(parser);\n", 0);
        constructByProtoParser->Parameter("infra::ProtoParser& parser");
        constructors->Add(constructByProtoParser);
        classFormatter->Add(constructors);
    }

    void MessageReferenceGenerator::GenerateGetters()
    {
        auto getters = std::make_shared<Access>("public");

        for (auto& field : message->fields)
        {
            auto index = std::distance(message->fields.data(), &field);
            auto functionGet = std::make_shared<Function>("Get", "return " + field->name + ";\n", ClassName() + "::Type<" + absl::StrCat(index) + ">&", 0);
            functionGet->Parameter("std::integral_constant<uint32_t, " + absl::StrCat(index) + ">");
            getters->Add(functionGet);
            auto functionConstGet = std::make_shared<Function>("Get", "return " + field->name + ";\n", ClassName() + "::Type<" + absl::StrCat(index) + ">", Function::fConst);
            functionConstGet->Parameter("std::integral_constant<uint32_t, " + absl::StrCat(index) + ">");
            getters->Add(functionConstGet);
            std::string result;
            DecayedReferenceVisitor visitor(result);
            field->Accept(visitor);
            auto functionConstGetDecayed = std::make_shared<Function>("GetDecayed", "return " + result + ";\n", ClassName() + "::DecayedType<" + absl::StrCat(index) + ">", Function::fConst);
            functionConstGetDecayed->Parameter("std::integral_constant<uint32_t, " + absl::StrCat(index) + ">");
            getters->Add(functionConstGetDecayed);
        }

        classFormatter->Add(getters);
    }

    void MessageReferenceGenerator::GenerateNestedMessages(Entities& formatter)
    {
        if (!message->nestedMessages.empty())
        {
            auto nestedMessages = std::make_shared<Namespace>("detail");

            for (auto& nestedMessage : message->nestedMessages)
                MessageReferenceGenerator(nestedMessage, message->name).Run(*nestedMessages);

            formatter.Add(nestedMessages);
        }
    }

    void MessageReferenceGenerator::GenerateFieldDeclarations()
    {
        if (!message->fields.empty())
        {
            auto fields = std::make_shared<Access>("public");

            std::string result;
            ReferenceStorageTypeVisitor visitor(result);
            for (auto& field : message->fields)
            {
                field->Accept(visitor);
                fields->Add(std::make_shared<DataMember>(field->name, result, "{}"));
            }

            classFormatter->Add(fields);
        }
    }

    void MessageReferenceGenerator::GenerateMaxMessageSize()
    {}

    std::string MessageReferenceGenerator::SerializerBody()
    {
        return "std::abort();\n";
    }

    std::string MessageReferenceGenerator::ClassName() const
    {
        return MessageGenerator::ClassName() + "Reference";
    }

    std::string MessageReferenceGenerator::ReferencedName() const
    {
        return "detail::" + ClassName();
    }

    std::string MessageReferenceGenerator::MessageSuffix() const
    {
        return "Reference";
    }

    ServiceGenerator::ServiceGenerator(const std::shared_ptr<const EchoService>& service, Entities& formatter)
        : service(service)
    {
        auto serviceClass = std::make_shared<Class>(service->name);
        serviceClass->Parent("public services::Service");
        serviceFormatter = serviceClass.get();
        formatter.Add(serviceClass);

        auto serviceProxyClass = std::make_shared<Class>(service->name + "Proxy");
        serviceProxyClass->Parent("public services::ServiceProxy");
        serviceProxyFormatter = serviceProxyClass.get();
        formatter.Add(serviceProxyClass);

        GenerateServiceConstructors();
        GenerateServiceProxyConstructors();
        GenerateServiceFunctions();
        GenerateServiceProxyFunctions();
        GenerateFieldConstants();
        GenerateMethodTypeList();
    }

    void ServiceGenerator::GenerateServiceConstructors()
    {
        auto constructors = std::make_shared<Access>("public");
        auto constructor = std::make_shared<Constructor>(service->name, "", 0);
        constructor->Parameter("services::Echo& echo");
        constructor->Initializer("services::Service(echo)");
        constructors->Add(constructor);

        constructor = std::make_shared<Constructor>(service->name, "", 0);
        constructor->Parameter("services::Echo& echo");
        constructor->Parameter("services::EchoChannel channel");
        constructor->Initializer("services::Service(echo, channel)");
        constructors->Add(constructor);
        serviceFormatter->Add(constructors);
    }

    void ServiceGenerator::GenerateServiceProxyConstructors()
    {
        auto constructors = std::make_shared<Access>("public");
        auto constructor = std::make_shared<Constructor>(service->name + "Proxy", "", 0);
        constructor->Parameter("services::Echo& echo");
        constructor->Initializer("services::ServiceProxy(echo, maxMessageSize)");
        constructors->Add(constructor);

        constructor = std::make_shared<Constructor>(service->name + "Proxy", "", 0);
        constructor->Parameter("services::Echo& echo");
        constructor->Parameter("services::EchoChannel channel");
        constructor->Initializer("services::ServiceProxy(echo, maxMessageSize, channel)");
        constructors->Add(constructor);
        serviceProxyFormatter->Add(constructors);
    }

    void ServiceGenerator::GenerateServiceFunctions()
    {
        auto functions = std::make_shared<Access>("public");

        for (auto& method : service->methods)
        {
            auto serviceMethod = std::make_shared<Function>(method.name, "", "void", Function::fVirtual | Function::fAbstract);
            if (method.parameter)
            {
                for (auto field : method.parameter->fields)
                {
                    std::string typeName;
                    ParameterTypeVisitor visitor(typeName);
                    field->Accept(visitor);
                    serviceMethod->Parameter(typeName + " " + field->name);
                }
            }
            functions->Add(serviceMethod);
        }

        auto acceptsService = std::make_shared<Function>("AcceptsService", AcceptsServiceBody(), "bool", Function::fConst | Function::fOverride);
        acceptsService->Parameter("uint32_t id");
        functions->Add(acceptsService);

        auto startMethod = std::make_shared<Function>("StartMethod", StartMethodBody(), "infra::SharedPtr<services::MethodDeserializer>", Function::fOverride);
        startMethod->Parameter("uint32_t serviceId");
        startMethod->Parameter("uint32_t methodId");
        startMethod->Parameter("uint32_t size");
        startMethod->Parameter("const services::EchoErrorPolicy& errorPolicy");
        functions->Add(startMethod);

        serviceFormatter->Add(functions);
    }

    void ServiceGenerator::GenerateServiceProxyFunctions()
    {
        auto functions = std::make_shared<Access>("public");

        for (auto& method : service->methods)
        {
            auto serviceMethod = std::make_shared<Function>(method.name, ProxyMethodBody(method), "void", 0);
            if (method.parameter)
            {
                for (auto field : method.parameter->fields)
                {
                    std::string typeName;
                    ParameterTypeVisitor visitor(typeName);
                    field->Accept(visitor);
                    serviceMethod->Parameter(typeName + " " + field->name);
                }
            }

            functions->Add(serviceMethod);
        }

        serviceProxyFormatter->Add(functions);
    }

    void ServiceGenerator::GenerateFieldConstants()
    {
        auto fields = std::make_shared<Access>("public");

        fields->Add(std::make_shared<DataMember>("serviceId", "static constexpr uint32_t", absl::StrCat(service->serviceId)));

        for (auto& method : service->methods)
            fields->Add(std::make_shared<DataMember>("id" + method.name, "static constexpr uint32_t", absl::StrCat(method.methodId)));

        fields->Add(std::make_shared<DataMember>("maxMessageSize", "static constexpr uint32_t", absl::StrCat(MaxMessageSize())));

        serviceFormatter->Add(fields);
        serviceProxyFormatter->Add(fields);
    }

    void ServiceGenerator::GenerateMethodTypeList()
    {
        auto methodTypeListAccess = std::make_shared<Access>("public");

        std::string definition;

        for (auto& method : service->methods)
            if (method.parameter != nullptr)
            {
                if (!definition.empty())
                    definition += ", ";
                definition += method.parameter->qualifiedName;
            }

        methodTypeListAccess->Add(std::make_shared<Using>("MethodTypeList", "infra::List<" + definition + ">"));

        serviceFormatter->Add(methodTypeListAccess);
        serviceProxyFormatter->Add(methodTypeListAccess);
    }

    uint32_t ServiceGenerator::MaxMessageSize() const
    {
        uint32_t result = 0;

        for (auto& method : service->methods)
        {
            if (method.parameter && !method.parameter->MaxMessageSize())
                result = std::numeric_limits<uint32_t>::max();
            else if (method.parameter)
                result = std::max<uint32_t>(infra::MaxVarIntSize(service->serviceId) + infra::MaxVarIntSize((method.methodId << 3) | 2) + 10 + *method.parameter->MaxMessageSize(), result);
            else
                result = std::max<uint32_t>(infra::MaxVarIntSize(service->serviceId) + infra::MaxVarIntSize((method.methodId << 3) | 2) + 10, result);
        }

        return result;
    }

    std::string ServiceGenerator::AcceptsServiceBody() const
    {
        std::ostringstream result;
        {
            google::protobuf::io::OstreamOutputStream stream(&result);
            google::protobuf::io::Printer printer(&stream, '$', nullptr);

            printer.Print("return serviceId == id;\n");
        }

        return result.str();
    }

    std::string ServiceGenerator::StartMethodBody() const
    {
        std::ostringstream result;
        {
            google::protobuf::io::OstreamOutputStream stream(&result);
            google::protobuf::io::Printer printer(&stream, '$', nullptr);

            printer.Print(R"(switch (methodId)
{
)");

            for (auto& method : service->methods)
            {
                if (method.parameter)
                    PrintMethodCaseWithParameter(method, printer);
                else
                    printer.Print(R"(    case id$name$:
        return Rpc().SerializerFactory(Channel()).MakeDeserializer<services::EmptyMessage>(infra::Function<void()>([this]() { $name$(); }));
)",
                        "name", method.name);
            }

            printer.Print(R"(    default:
        errorPolicy.MethodNotFound(serviceId, methodId);
        return Rpc().SerializerFactory(Channel()).MakeDummyDeserializer(Rpc(), Channel());
)");

            printer.Print("}\n");
        }

        return result.str();
    }

    void ServiceGenerator::PrintMethodCaseWithParameter(const EchoMethod& method, google::protobuf::io::Printer& printer) const
    {
        printer.Print(R"(    case id$name$:
        return Rpc().SerializerFactory(Channel()).MakeDeserializer<$argument$)",
            "name", method.name, "argument", method.parameter->qualifiedName);

        for (auto& field : method.parameter->fields)
        {
            std::string typeName;
            ParameterTypeVisitor visitor(typeName);
            field->Accept(visitor);

            printer.Print(", $type$", "type", typeName);
        }

        printer.Print(">(infra::Function<void(");

        for (auto& field : method.parameter->fields)
        {
            if (&field != &method.parameter->fields.front())
                printer.Print(", ");

            std::string typeName;
            ParameterTypeVisitor visitor(typeName);
            field->Accept(visitor);

            printer.Print("$type$", "type", typeName);
        }

        printer.Print(")>([this](");

        for (auto& field : method.parameter->fields)
        {
            auto index = std::distance(&method.parameter->fields.front(), &field);
            if (index != 0)
                printer.Print(", ");

            std::string typeName;
            ParameterTypeVisitor visitor(typeName);
            field->Accept(visitor);

            printer.Print("$type$ v$index$", "type", typeName, "index", absl::StrCat(index));
        }

        printer.Print(R"() { $name$()",
            "name", method.name);

        for (auto& field : method.parameter->fields)
        {
            auto index = std::distance(&method.parameter->fields.front(), &field);
            if (index != 0)
                printer.Print(", ");

            printer.Print("v$index$", "index", absl::StrCat(index));
        }

        printer.Print(R"(); }));
)");
    }

    std::string ServiceGenerator::ProxyMethodBody(const EchoMethod& method) const
    {
        std::ostringstream result;
        {
            google::protobuf::io::OstreamOutputStream stream(&result);
            google::protobuf::io::Printer printer(&stream, '$', nullptr);

            if (method.parameter != nullptr)
            {
                printer.Print(R"(auto serializer = Rpc().SerializerFactory(Channel()).MakeSerializer<$type$)", "type", method.parameter->qualifiedName);

                for (auto& field : method.parameter->fields)
                {
                    std::string typeName;
                    ParameterTypeVisitor visitor(typeName);
                    field->Accept(visitor);
                    printer.Print(", $type$", "type", typeName);
                }
            }
            else
                printer.Print(R"(auto serializer = Rpc().SerializerFactory(Channel()).MakeSerializer<services::EmptyMessage)");

            printer.Print(">(serviceId, $methodId$", "methodId", absl::StrCat(method.methodId));

            if (method.parameter != nullptr)
                for (const auto& field : method.parameter->fields)
                    printer.Print(", $field$", "field", field->name);

            printer.Print(R"();
SetSerializer(serializer);
)");
        }

        return result.str();
    }

    TracingServiceGenerator::TracingServiceGenerator(const std::shared_ptr<const EchoService>& service)
        : service(service)
    {}

    void TracingServiceGenerator::Generate(Entities& formatter)
    {
        auto serviceClass = std::make_shared<Class>(service->name + NamePrefix() + "Tracer");
        serviceClass->Parent("public services::ServiceTracer");
        serviceFormatter = serviceClass.get();
        formatter.Add(serviceClass);

        GenerateServiceConstructors(NamePrefix());
        GenerateServiceFunctions();
        GenerateFieldConstants();
        GenerateDataMembers();
    }

    std::string TracingServiceGenerator::NamePrefix() const
    {
        return "";
    }

    void TracingServiceGenerator::TraceParameters(const EchoMethod& method, google::protobuf::io::Printer& printer) const
    {
        if (method.parameter)
            for (auto& field : method.parameter->fields)
            {
                if (&field != &method.parameter->fields.front())
                    printer.Print(R"(            tracer.Continue() << ", ";
)");
                printer.Print("            services::PrintField(argument.$field$, tracer);\n", "field", field->name);
            }
    }

    void TracingServiceGenerator::GenerateServiceConstructors(const std::string& namePrefix)
    {
        auto constructors = std::make_shared<Access>("public");
        auto constructor = std::make_shared<Constructor>(service->name + namePrefix + "Tracer", "tracingEcho.AddServiceTracer(*this);\n", 0);
        constructor->Parameter("services::TracingEchoOnStreams& tracingEcho");
        constructor->Initializer("services::ServiceTracer(serviceId)");
        constructor->Initializer("tracingEcho(tracingEcho)");
        constructors->Add(constructor);

        constructors->Add(std::make_shared<Constructor>("~" + service->name + namePrefix + "Tracer", "tracingEcho.RemoveServiceTracer(*this);\n", 0));

        serviceFormatter->Add(constructors);
    }

    void TracingServiceGenerator::GenerateServiceFunctions()
    {
        auto functions = std::make_shared<Access>("public");

        auto handle = std::make_shared<Function>("TraceMethod", TraceMethodBody(), "void", Function::fOverride | Function::fConst);
        handle->Parameter("uint32_t methodId");
        handle->Parameter("infra::ProtoLengthDelimited& contents");
        handle->Parameter("services::Tracer& tracer");
        functions->Add(handle);

        serviceFormatter->Add(functions);
    }

    void TracingServiceGenerator::GenerateFieldConstants()
    {
        auto fields = std::make_shared<Access>("public");

        fields->Add(std::make_shared<DataMember>("serviceId", "static const uint32_t", absl::StrCat(service->serviceId)));

        for (auto& method : service->methods)
            fields->Add(std::make_shared<DataMember>("id" + method.name, "static const uint32_t", absl::StrCat(method.methodId)));

        serviceFormatter->Add(fields);
    }

    void TracingServiceGenerator::GenerateDataMembers()
    {
        auto dataMembers = std::make_shared<Access>("public");

        dataMembers->Add(std::make_shared<DataMember>("tracingEcho", "services::TracingEchoOnStreams&"));

        serviceFormatter->Add(dataMembers);
    }

    std::string TracingServiceGenerator::TraceMethodBody() const
    {
        std::ostringstream result;
        {
            google::protobuf::io::OstreamOutputStream stream(&result);
            google::protobuf::io::Printer printer(&stream, '$', nullptr);

            if (!service->methods.empty())
            {
                printer.Print(R"(infra::ProtoParser parser(contents.Parser());

switch (methodId)
{
)");

                for (auto& method : service->methods)
                {
                    printer.Print(R"(    case id$name$:
    {
)",
                        "name", method.name);
                    if (method.parameter)
                        printer.Print("        $argument$ argument(parser);\n", "argument", method.parameter->qualifiedName);
                    printer.Print(R"(        if (!parser.FormatFailed())
        {
            tracer.Continue() << "$servicename$.$name$(";
)",
                        "servicename", service->name, "name", method.name);

                    TraceParameters(method, printer);

                    printer.Print(R"_(            tracer.Continue() << ")";
        }
        else
            tracer.Continue() << "$servicename$.$name$(parse error)";
        break;
    }
)_",
                        "servicename", service->name, "name", method.name);
                }

                printer.Print(R"(    default:
        tracer.Continue() << "$servicename$ method " << methodId << " not found";
)",
                    "servicename", service->name);

                printer.Print("}\n");
            }
            else
                printer.Print(R"(tracer.Continue() << "$servicename$ method " << methodId << " not found";\ncontents.SkipEverything();\n)", "servicename", service->name);
        }

        return result.str();
    }

    NullTracingServiceGenerator::NullTracingServiceGenerator(const std::shared_ptr<const EchoService>& service, Entities& formatter)
        : service(service)
    {
        auto serviceClass = std::make_shared<Class>(service->name + "NullTracer");
        serviceClass->Parent("public services::ServiceNullTracer");
        serviceFormatter = serviceClass.get();
        formatter.Add(serviceClass);

        GenerateServiceConstructors();
        GenerateServiceFunctions();
        GenerateFieldConstants();
        GenerateDataMembers();
    }

    void NullTracingServiceGenerator::GenerateServiceConstructors()
    {
        auto constructors = std::make_shared<Access>("public");
        auto constructor = std::make_shared<Constructor>(service->name + "NullTracer", "tracingEcho.AddServiceTracer(*this);\n", 0);
        constructor->Parameter("services::TracingEchoOnStreams& tracingEcho");
        constructor->Initializer("services::ServiceNullTracer(serviceId)");
        constructor->Initializer("tracingEcho(tracingEcho)");
        constructors->Add(constructor);

        constructors->Add(std::make_shared<Constructor>("~" + service->name + "NullTracer", "tracingEcho.RemoveServiceTracer(*this);\n", 0));

        serviceFormatter->Add(constructors);
    }

    void NullTracingServiceGenerator::GenerateServiceFunctions()
    {
        auto functions = std::make_shared<Access>("public");

        auto handle = std::make_shared<Function>("TraceMethod", "contents.SkipEverything();\n", "void", Function::fOverride | Function::fConst);
        handle->Parameter("uint32_t methodId");
        handle->Parameter("infra::ProtoLengthDelimited& contents");
        handle->Parameter("services::Tracer& tracer");
        functions->Add(handle);

        serviceFormatter->Add(functions);
    }

    void NullTracingServiceGenerator::GenerateFieldConstants()
    {
        auto fields = std::make_shared<Access>("public");

        fields->Add(std::make_shared<DataMember>("serviceId", "static const uint32_t", absl::StrCat(service->serviceId)));

        serviceFormatter->Add(fields);
    }

    void NullTracingServiceGenerator::GenerateDataMembers()
    {
        auto dataMembers = std::make_shared<Access>("public");

        dataMembers->Add(std::make_shared<DataMember>("tracingEcho", "services::TracingEchoOnStreams&"));

        serviceFormatter->Add(dataMembers);
    }

    NameTracingServiceGenerator::NameTracingServiceGenerator(const std::shared_ptr<const EchoService>& service)
        : TracingServiceGenerator(service)
    {}

    std::string NameTracingServiceGenerator::NamePrefix() const
    {
        return "Name";
    }

    void NameTracingServiceGenerator::TraceParameters([[maybe_unused]] const EchoMethod& method, [[maybe_unused]] google::protobuf::io::Printer& printer) const
    {}

    EchoGenerator::EchoGenerator(google::protobuf::compiler::GeneratorContext* generatorContext, const std::string& name, const google::protobuf::FileDescriptor* file)
        : stream(generatorContext->Open(name))
        , printer(stream.get(), '$', nullptr)
        , formatter(true)
        , file(file)
    {
        auto includesByHeader = std::make_shared<IncludesByHeader>();
        includesByHeader->Path("infra/util/BoundedString.hpp");
        includesByHeader->Path("infra/util/BoundedVector.hpp");
        includesByHeader->Path("infra/util/VariadicTemplates.hpp");
        includesByHeader->Path("protobuf/echo/Echo.hpp");
        includesByHeader->Path("infra/syntax/ProtoFormatter.hpp");
        includesByHeader->Path("infra/syntax/ProtoParser.hpp");

        EchoRoot root(*file);

        for (auto& dependency : root.GetFile(*file)->dependencies)
            includesByHeader->Path("generated/echo/" + dependency->name + ".pb.hpp");

        formatter.Add(includesByHeader);
        auto includesBySource = std::make_shared<IncludesBySource>();
        includesBySource->Path("generated/echo/" + root.GetFile(*file)->name + ".pb.hpp");
        formatter.Add(includesBySource);

        Entities* currentEntity = &formatter;
        for (auto& package : root.GetFile(*file)->packageParts)
        {
            auto newNamespace = std::make_shared<Namespace>(package);
            auto newEntity = newNamespace.get();
            currentEntity->Add(newNamespace);
            currentEntity = newEntity;
        }

        for (auto& enum_ : root.GetFile(*file)->enums)
        {
            enumGenerators.emplace_back(std::make_shared<EnumGenerator>(enum_));
            enumGenerators.back()->Run(*currentEntity);
        }

        for (auto& message : root.GetFile(*file)->messages)
        {
            MessageEnumGenerator messageEnumGenerator(message);
            messageEnumGenerator.Run(*currentEntity);
            messageReferenceGenerators.emplace_back(std::make_shared<MessageReferenceGenerator>(message, ""));
            messageReferenceGenerators.back()->Run(*currentEntity);
            messageGenerators.emplace_back(std::make_shared<MessageGenerator>(message, ""));
            messageGenerators.back()->Run(*currentEntity);
        }

        for (auto& service : root.GetFile(*file)->services)
            serviceGenerators.emplace_back(std::make_shared<ServiceGenerator>(service, *currentEntity));
    }

    void EchoGenerator::GenerateHeader()
    {
        GenerateTopHeaderGuard();
        formatter.PrintHeader(printer);
        GenerateBottomHeaderGuard();
    }

    void EchoGenerator::GenerateSource()
    {
        printer.Print(R"(// Generated by the protocol buffer compiler.  DO NOT EDIT!
// source: $filename$

)",
            "filename", file->name());

        formatter.PrintSource(printer, "");
    }

    void EchoGenerator::GenerateTopHeaderGuard()
    {
        std::string filename_identifier = google::protobuf::compiler::cpp::FilenameIdentifier(file->name());

        printer.Print(R"(// Generated by the protocol buffer compiler.  DO NOT EDIT!
// source: $filename$

#ifndef echo_$filename_identifier$
#define echo_$filename_identifier$

)",
            "filename", file->name(), "filename_identifier", filename_identifier);
    }

    void EchoGenerator::GenerateBottomHeaderGuard()
    {
        printer.Print("\n#endif\n");
    }

    TracingEchoGenerator::TracingEchoGenerator(google::protobuf::compiler::GeneratorContext* generatorContext, const std::string& name, const google::protobuf::FileDescriptor* file)
        : stream(generatorContext->Open(name))
        , printer(stream.get(), '$', nullptr)
        , formatter(true)
        , file(file)
    {
        EchoRoot root(*file);

        auto includesByHeader = std::make_shared<IncludesByHeader>();
        includesByHeader->Path("generated/echo/" + root.GetFile(*file)->name + ".pb.hpp");
        includesByHeader->Path("protobuf/echo/TracingEcho.hpp");
        formatter.Add(includesByHeader);

        auto includesBySource = std::make_shared<IncludesBySource>();
        includesBySource->Path("generated/echo/Tracing" + root.GetFile(*file)->name + ".pb.hpp");
        formatter.Add(includesBySource);

        Entities* currentEntity = &formatter;
        for (auto& package : root.GetFile(*file)->packageParts)
        {
            auto newNamespace = std::make_shared<Namespace>(package);
            auto newEntity = newNamespace.get();
            currentEntity->Add(newNamespace);
            currentEntity = newEntity;
        }

        for (auto& service : root.GetFile(*file)->services)
        {
            tracingServiceGenerators.emplace_back(std::make_shared<TracingServiceGenerator>(service));
            tracingServiceGenerators.back()->Generate(*currentEntity);
            nullTracingServiceGenerators.emplace_back(std::make_shared<NullTracingServiceGenerator>(service, *currentEntity));
            nameTracingServiceGenerators.emplace_back(std::make_shared<NameTracingServiceGenerator>(service));
            nameTracingServiceGenerators.back()->Generate(*currentEntity);
        }
    }

    void TracingEchoGenerator::GenerateHeader()
    {
        GenerateTopHeaderGuard();
        formatter.PrintHeader(printer);
        GenerateBottomHeaderGuard();
    }

    void TracingEchoGenerator::GenerateSource()
    {
        printer.Print(R"(// Generated by the protocol buffer compiler.  DO NOT EDIT!
// source: $filename$

)",
            "filename", file->name());

        formatter.PrintSource(printer, "");
    }

    void TracingEchoGenerator::GenerateTopHeaderGuard()
    {
        std::string filename_identifier = google::protobuf::compiler::cpp::FilenameIdentifier(file->name());

        printer.Print(R"(// Generated by the protocol buffer compiler.  DO NOT EDIT!
// source: $filename$

#ifndef echo_tracing_$filename_identifier$
#define echo_tracing_$filename_identifier$

)",
            "filename", file->name(), "filename_identifier", filename_identifier);
    }

    void TracingEchoGenerator::GenerateBottomHeaderGuard()
    {
        printer.Print("\n#endif\n");
    }
}
