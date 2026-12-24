<!-- markdownlint-disable MD024 -->

# amp-embedded-infra-lib Changelog

All notable changes to this project will be documented in this file.


The format is based on [Keep a Changelog](http://keepachangelog.com/en/1.0.0/)

## [10.0.0](https://github.com/philips-software/amp-embedded-infra-lib/compare/v9.1.0...v10.0.0) (2026-12-24)


### ⚠ BREAKING CHANGES

* refresh GattClient proto interface and solve race conditions ([#1304](https://github.com/philips-software/amp-embedded-infra-lib/issues/1304))
* removal of SendSecurityRequest in GapPeripheral service ([#1293](https://github.com/philips-software/amp-embedded-infra-lib/issues/1293))
* change GattClient ECHO interface ([#1245](https://github.com/philips-software/amp-embedded-infra-lib/issues/1245))
* expand GapCentral ECHO interface ([#1196](https://github.com/philips-software/amp-embedded-infra-lib/issues/1196))

### Features

* Adapt gap central to SetSecurityPreferences ([#1397](https://github.com/philips-software/amp-embedded-infra-lib/issues/1397)) ([007a89e](https://github.com/philips-software/amp-embedded-infra-lib/commit/007a89efea83819b4b1c29b4e4c7ba2b1135cfc7))
* Add ConfigurationStoreAccess::IsAwaitingWrite ([#1368](https://github.com/philips-software/amp-embedded-infra-lib/issues/1368)) ([c282db0](https://github.com/philips-software/amp-embedded-infra-lib/commit/c282db0ce030365e65cdda3acbd7da32824b55f1)), refs [#1370](https://github.com/philips-software/amp-embedded-infra-lib/issues/1370)
* Add custom crypto struct declarations ([#1409](https://github.com/philips-software/amp-embedded-infra-lib/issues/1409)) ([2118602](https://github.com/philips-software/amp-embedded-infra-lib/commit/21186025dd713df66af5a7d44a73f71f7037fa2f))
* Add DoubleBufferedSerialCommunication ([#1253](https://github.com/philips-software/amp-embedded-infra-lib/issues/1253)) ([0562426](https://github.com/philips-software/amp-embedded-infra-lib/commit/056242663479e8d6cf138598ca12dbb98ed1e116))
* Add full ipv6 multicast group support to bsd and win ([#1312](https://github.com/philips-software/amp-embedded-infra-lib/issues/1312)) ([dfa5614](https://github.com/philips-software/amp-embedded-infra-lib/commit/dfa56147333624cdfab31ea30045c45306798fb6))
* Add in-memory flash implementations to hal/generic ([#1439](https://github.com/philips-software/amp-embedded-infra-lib/issues/1439)) ([8f87136](https://github.com/philips-software/amp-embedded-infra-lib/commit/8f871369a1179581bfcd97413779137ee69a55d2))
* Add methods to bonding to propagate if bond storage is persisted ([#1366](https://github.com/philips-software/amp-embedded-infra-lib/issues/1366)) ([b06168b](https://github.com/philips-software/amp-embedded-infra-lib/commit/b06168b7a98c8720a16afdcf39bcdf8fb42b0161))
* Add mock for gatt client mtu exchange ([#1251](https://github.com/philips-software/amp-embedded-infra-lib/issues/1251)) ([fafa551](https://github.com/philips-software/amp-embedded-infra-lib/commit/fafa551f9c205f60684adb65052c8d2b0145d373))
* Add moveable gpiopins ([#1420](https://github.com/philips-software/amp-embedded-infra-lib/issues/1420)) ([afd8476](https://github.com/philips-software/amp-embedded-infra-lib/commit/afd847624d261316373141a3b40ba5100b0ea8c4))
* Add passkey auth interfaces for gap peripheral ([#1243](https://github.com/philips-software/amp-embedded-infra-lib/issues/1243)) ([149ae25](https://github.com/philips-software/amp-embedded-infra-lib/commit/149ae25f1c042300430ef97e40939f67f51cf5c8))
* Add PowerDown and PowerUp to SmiPhy ([#1433](https://github.com/philips-software/amp-embedded-infra-lib/issues/1433)) ([7f2ec48](https://github.com/philips-software/amp-embedded-infra-lib/commit/7f2ec48e99687841a039fcd7f1c6fdb933f8a19f))
* Add RemoveBondWithAddress and GetBondList for BLE peripehral ([#1348](https://github.com/philips-software/amp-embedded-infra-lib/issues/1348)) ([8c70edc](https://github.com/philips-software/amp-embedded-infra-lib/commit/8c70edc5ea124aa6fd2e322526f985db06172d57))
* Add SetDeviceName to Gap ([#1369](https://github.com/philips-software/amp-embedded-infra-lib/issues/1369)) ([062960b](https://github.com/philips-software/amp-embedded-infra-lib/commit/062960bf437b54ccea79795fd94f77aa89b83fb9))
* Add SetIdentityAddress to gap peripheral ([#1371](https://github.com/philips-software/amp-embedded-infra-lib/issues/1371)) ([7e0fe11](https://github.com/philips-software/amp-embedded-infra-lib/commit/7e0fe118153536f4fb183953f50c73f4fbc1a42b))
* Add SingleInstance and DestructionGuard interfaces ([#1151](https://github.com/philips-software/amp-embedded-infra-lib/issues/1151)) ([6894c2d](https://github.com/philips-software/amp-embedded-infra-lib/commit/6894c2d927839e8c9832d71ae183e894c93a1ac7))
* Add TimerLimitedRepeating start with specified timeout ([#1374](https://github.com/philips-software/amp-embedded-infra-lib/issues/1374)) ([e518965](https://github.com/philips-software/amp-embedded-infra-lib/commit/e51896545efb6a00fee3ddf67f8e5de54f3efe3f))
* Allow optional providing claimable resource to ClaimingGattClientAdapter ([#1306](https://github.com/philips-software/amp-embedded-infra-lib/issues/1306)) ([944fbf4](https://github.com/philips-software/amp-embedded-infra-lib/commit/944fbf4a2c310ec5dde6b7cb79b0f7c387c44ee9))
* **ble:** Add BLE bond name storage interface ([#1295](https://github.com/philips-software/amp-embedded-infra-lib/issues/1295)) ([775eb0f](https://github.com/philips-software/amp-embedded-infra-lib/commit/775eb0feee25ef31c7dee194b0e9c5b513ef0ed2))
* **ble:** Specific role support for bond storage synchronizer ([#1313](https://github.com/philips-software/amp-embedded-infra-lib/issues/1313)) ([3b78999](https://github.com/philips-software/amp-embedded-infra-lib/commit/3b789992659cf4fac129e0657f5b2421871a5b26))
* Change GattClient ECHO interface ([#1245](https://github.com/philips-software/amp-embedded-infra-lib/issues/1245)) ([cabe803](https://github.com/philips-software/amp-embedded-infra-lib/commit/cabe803156c4ae9766db548c1e728a18a1c4f1d2))
* Changed interface for Dtm::StopTest to take an AutoResetFunction instead of a normal Function ([#1276](https://github.com/philips-software/amp-embedded-infra-lib/issues/1276)) ([4ac7c4a](https://github.com/philips-software/amp-embedded-infra-lib/commit/4ac7c4a01e0d21067e3ef244fd537a61556d3ce5))
* Decorator for duplicated commands detection ([#1300](https://github.com/philips-software/amp-embedded-infra-lib/issues/1300)) ([66e19ba](https://github.com/philips-software/amp-embedded-infra-lib/commit/66e19bac7a58140ef161b4287a88b679e61a5c9f))
* **echo/ble:** Add filtering for service UUID during central device discovery ([#1407](https://github.com/philips-software/amp-embedded-infra-lib/issues/1407)) ([45e74f1](https://github.com/philips-software/amp-embedded-infra-lib/commit/45e74f1f2b9d0a9ad0d38fac8cf0ab7190aa5655))
* **echo:** Add BondInformation::persisted flag to Gap services ([#1365](https://github.com/philips-software/amp-embedded-infra-lib/issues/1365)) ([d30999d](https://github.com/philips-software/amp-embedded-infra-lib/commit/d30999d9e9402702368f5b3b18085975a56e832e))
* Enable lwip checksum in software as option ([#1267](https://github.com/philips-software/amp-embedded-infra-lib/issues/1267)) ([0be8534](https://github.com/philips-software/amp-embedded-infra-lib/commit/0be8534a2a11c4acaf7629c9b1aef443a6d58148))
* Enable splitting SesameWindowed buffers into 2 or 3 ([#1260](https://github.com/philips-software/amp-embedded-infra-lib/issues/1260)) ([90cb593](https://github.com/philips-software/amp-embedded-infra-lib/commit/90cb593c29af70b63466bf3c537317c1eff014ef))
* Expand GapCentral ECHO interface ([#1196](https://github.com/philips-software/amp-embedded-infra-lib/issues/1196)) ([0119fad](https://github.com/philips-software/amp-embedded-infra-lib/commit/0119fadeaca331b6b56b9168ba83346c9cdd6c50))
* In EchoOnStreams request only as much as needed for the current packet ([#1246](https://github.com/philips-software/amp-embedded-infra-lib/issues/1246)) ([f69cbe9](https://github.com/philips-software/amp-embedded-infra-lib/commit/f69cbe9df9fe1cd573ca965f60a1326a6845247c))
* **infra/util:** Add TrailingZeroRemoved for bounded strings ([#1434](https://github.com/philips-software/amp-embedded-infra-lib/issues/1434)) ([d82e5e3](https://github.com/philips-software/amp-embedded-infra-lib/commit/d82e5e353b2e53f3f3b980a901f41ebfaa4e5061))
* IPv6 support for BSD and Win connections ([#1230](https://github.com/philips-software/amp-embedded-infra-lib/issues/1230)) ([462eddc](https://github.com/philips-software/amp-embedded-infra-lib/commit/462eddc50b3936cccd78b71bd18448e79b76c6f8))
* Log error when aborting on uninitialized function call ([#1302](https://github.com/philips-software/amp-embedded-infra-lib/issues/1302)) ([84be9bf](https://github.com/philips-software/amp-embedded-infra-lib/commit/84be9bfe7fc9bb79e90825b2c9b9ed0611499229))
* **lwip:** Enhanced mbedTLS and lwIP with vendor flexibility and dependency removal ([#1337](https://github.com/philips-software/amp-embedded-infra-lib/issues/1337)) ([27d7723](https://github.com/philips-software/amp-embedded-infra-lib/commit/27d772355ccabf5260dc8dedc8e23f4489de28f2))
* **mbedTLS:** Refactored, upgraded and removed deprecated mbedTLSv3 calls ([#1326](https://github.com/philips-software/amp-embedded-infra-lib/issues/1326)) ([82fda59](https://github.com/philips-software/amp-embedded-infra-lib/commit/82fda59dc0a5d6e9d8af0e4f0d120abebed3d06e))
* Move hal/interfaces/BleDtm -&gt; services/ble/Dtm ([#1272](https://github.com/philips-software/amp-embedded-infra-lib/issues/1272)) ([5c031d2](https://github.com/philips-software/amp-embedded-infra-lib/commit/5c031d2c6df635a4e17c7c65ea850796fe144cf6))
* Name resolver using internal lwip dns client ([#1384](https://github.com/philips-software/amp-embedded-infra-lib/issues/1384)) ([36fb4cf](https://github.com/philips-software/amp-embedded-infra-lib/commit/36fb4cff744efba13bad172d5c36d17a009d7bc0))
* Optimized JsonString::ToStdString ([#1318](https://github.com/philips-software/amp-embedded-infra-lib/issues/1318)) ([908c5e5](https://github.com/philips-software/amp-embedded-infra-lib/commit/908c5e597e4e353467574b248b77bfa0970a2f34))
* Optional bool json navigator ([#1382](https://github.com/philips-software/amp-embedded-infra-lib/issues/1382)) ([af122f4](https://github.com/philips-software/amp-embedded-infra-lib/commit/af122f4b9e4e9cc7ba2ee5be3f1a25238dde9a37))
* Pure stateguard interface for BLE ([#1305](https://github.com/philips-software/amp-embedded-infra-lib/issues/1305)) ([ac578ae](https://github.com/philips-software/amp-embedded-infra-lib/commit/ac578ae5b2c24aeb26d4806a5eed13579ba5968c))
* Refresh GattClient proto interface and solve race conditions ([#1304](https://github.com/philips-software/amp-embedded-infra-lib/issues/1304)) ([b237358](https://github.com/philips-software/amp-embedded-infra-lib/commit/b23735823dc33fa9e86442f751cec10f81bedbf0))
* Removal of SendSecurityRequest in GapPeripheral service ([#1293](https://github.com/philips-software/amp-embedded-infra-lib/issues/1293)) ([5bc0a0d](https://github.com/philips-software/amp-embedded-infra-lib/commit/5bc0a0d9170bc4c1f85a5b1f05ce4a9b32f30a6e))
* **services/nimble:** Add the nimble adapter ([#1455](https://github.com/philips-software/amp-embedded-infra-lib/issues/1455)) ([be9710f](https://github.com/philips-software/amp-embedded-infra-lib/commit/be9710fe11ce4ae6b0e56adb6003292d25698d6a))
* **services/util:** Make SmiPhy Read and Write public ([#1437](https://github.com/philips-software/amp-embedded-infra-lib/issues/1437)) ([0151177](https://github.com/philips-software/amp-embedded-infra-lib/commit/015117780b4c7582cfcce87d3b06c1abf6747a7d))
* Trace binary data as ascii in http client ([#1287](https://github.com/philips-software/amp-embedded-infra-lib/issues/1287)) ([0c853cf](https://github.com/philips-software/amp-embedded-infra-lib/commit/0c853cfc743f7c6ab86f0778f82e160988d9fe45))
* Update StdStringInputStream to use std::string_view ([#1298](https://github.com/philips-software/amp-embedded-infra-lib/issues/1298)) ([40bc60c](https://github.com/philips-software/amp-embedded-infra-lib/commit/40bc60c5f9a2c2c41bce11ad9da3906aafe97d84))


### Bug Fixes

* **ble/nimble:** Assert on unsupported IO capabilities ([#1483](https://github.com/philips-software/amp-embedded-infra-lib/issues/1483)) ([fd29cd9](https://github.com/philips-software/amp-embedded-infra-lib/commit/fd29cd9a53de9d277d8e18cbdf58083d9b5aeb03))
* Calling 'FlashEcho::Stop' did not always result in MethodDone ([#1349](https://github.com/philips-software/amp-embedded-infra-lib/issues/1349)) ([c2835de](https://github.com/philips-software/amp-embedded-infra-lib/commit/c2835de4b58a0eb6673b8f9c3154a0c97061af3c))
* Close connection on a null HttpClient observer ([#1354](https://github.com/philips-software/amp-embedded-infra-lib/issues/1354)) ([efd15d6](https://github.com/philips-software/amp-embedded-infra-lib/commit/efd15d633d0f634ab0f218885e45e2e210487f54))
* **COBS:** Discard messages received before the peer's init in MessageCommunicationWindowed ([#1470](https://github.com/philips-software/amp-embedded-infra-lib/issues/1470)) ([7d89f1c](https://github.com/philips-software/amp-embedded-infra-lib/commit/7d89f1c74710e9f640eedf9c6b687c0c769cd7f3))
* Communication stall after TLS session ticket ([0be8534](https://github.com/philips-software/amp-embedded-infra-lib/commit/0be8534a2a11c4acaf7629c9b1aef443a6d58148))
* Echo (de)serialization for bounded repeated nested messages ([#1236](https://github.com/philips-software/amp-embedded-infra-lib/issues/1236)) ([7c8e1d2](https://github.com/philips-software/amp-embedded-infra-lib/commit/7c8e1d28830148ca57070b0f71fef6628a197b45))
* **echo:** Add missing MethodDone after failed DiffieHellman key exchange ([#1352](https://github.com/philips-software/amp-embedded-infra-lib/issues/1352)) ([391c0ac](https://github.com/philips-software/amp-embedded-infra-lib/commit/391c0ac66772698d7be0ace4b32b975e966e44f6))
* **echo:** Cancel policy-deferred send requests on reset ([#1357](https://github.com/philips-software/amp-embedded-infra-lib/issues/1357)) ([712a694](https://github.com/philips-software/amp-embedded-infra-lib/commit/712a694e91fe9aeb45e32b2f4bab9b7fabc70239))
* **echo:** Cancelling request send now also cancels EchoPolicy ([#1356](https://github.com/philips-software/amp-embedded-infra-lib/issues/1356)) ([232372a](https://github.com/philips-software/amp-embedded-infra-lib/commit/232372a44b1df73bf9353e92b5cd587b2f4f4205))
* **echo:** Clear buffered tracer state on reset ([#1383](https://github.com/philips-software/amp-embedded-infra-lib/issues/1383)) ([a4f8743](https://github.com/philips-software/amp-embedded-infra-lib/commit/a4f87432506a334678423d620f0d0c14f4564820))
* **echo:** Crash on destruction of TracingEchoOnStreamsDescendant with a partially received message ([#1353](https://github.com/philips-software/amp-embedded-infra-lib/issues/1353)) ([ae2d168](https://github.com/philips-software/amp-embedded-infra-lib/commit/ae2d168939164ea1bea783db90b578d5525a0940))
* **echo:** Only cancel a FlashEcho response request that is still pending ([#1484](https://github.com/philips-software/amp-embedded-infra-lib/issues/1484)) ([a85f1c7](https://github.com/philips-software/amp-embedded-infra-lib/commit/a85f1c7190ac9fcf768a45052b3d5238c43e9b47))
* **echo:** Truncated messages with repeated fields when sent in multiple parts ([#1375](https://github.com/philips-software/amp-embedded-infra-lib/issues/1375)) ([c13ddf3](https://github.com/philips-software/amp-embedded-infra-lib/commit/c13ddf3fc92d491fb9476a3a0385f9d39ba80db9))
* Enforce InterfaceConnector singleton invariants with really_assert ([#1342](https://github.com/philips-software/amp-embedded-infra-lib/issues/1342)) ([0a605fe](https://github.com/philips-software/amp-embedded-infra-lib/commit/0a605fe1f43e8804fb0e58af54d708b9ec433a65))
* Ensure SendStreamAvailable is ignored after observer detach ([#1299](https://github.com/philips-software/amp-embedded-infra-lib/issues/1299)) ([53776aa](https://github.com/philips-software/amp-embedded-infra-lib/commit/53776aa127e1e6695b45b31d3a32c9d2aceb2238))
* Fix sesame received decryption Finish outputs leftover after Update ([#1237](https://github.com/philips-software/amp-embedded-infra-lib/issues/1237)) ([f0744c2](https://github.com/philips-software/amp-embedded-infra-lib/commit/f0744c221e31e662d4f74017e4911f6432c29051))
* Guard MessageCommunicationCobs against receiving a message before an observer is attached ([#1290](https://github.com/philips-software/amp-embedded-infra-lib/issues/1290)) ([4f09c5c](https://github.com/philips-software/amp-embedded-infra-lib/commit/4f09c5c5a5b1862d1ffd94a48039b451f5aecaf1))
* Handle nullptr in currentBuffer in DatagramExchangeLwIP::UdpReader::ExtractContiguousRange ([#1269](https://github.com/philips-software/amp-embedded-infra-lib/issues/1269)) ([8ea4ce7](https://github.com/philips-software/amp-embedded-infra-lib/commit/8ea4ce7f48a518dc5da5893b5111971824e629bd))
* Http path and headers larger than available stream size ([#1292](https://github.com/philips-software/amp-embedded-infra-lib/issues/1292)) ([4b69802](https://github.com/philips-software/amp-embedded-infra-lib/commit/4b698024952590e33fb49fca917ceb59ffe5caf7))
* Increase host network event dispatcher capacity to 1024 ([#1277](https://github.com/philips-software/amp-embedded-infra-lib/issues/1277)) ([0af913e](https://github.com/philips-software/amp-embedded-infra-lib/commit/0af913e302bbc22b9838e4b2c828e5fe4945213a))
* **infra/syntax:** Include what the headers use ([#1334](https://github.com/philips-software/amp-embedded-infra-lib/issues/1334)) ([bcf1a43](https://github.com/philips-software/amp-embedded-infra-lib/commit/bcf1a439ad892c4edd97ff0ea58b3174b6aaf870)), refs [#1121](https://github.com/philips-software/amp-embedded-infra-lib/issues/1121)
* **infra/syntax:** Report a JSON number that does not fit int64_t ([#1340](https://github.com/philips-software/amp-embedded-infra-lib/issues/1340)) ([bfc21cf](https://github.com/philips-software/amp-embedded-infra-lib/commit/bfc21cf65692b55d8d807b46983593ac94db9901))
* **infra/util:** Allow BoundedVector::swap with a full vector ([#1332](https://github.com/philips-software/amp-embedded-infra-lib/issues/1332)) ([59f709a](https://github.com/philips-software/amp-embedded-infra-lib/commit/59f709a9bf36e1a16039de3da5e003e72a173a41))
* **infra/util:** Construct, not assign, elements inserted past the end of BoundedVector ([#1380](https://github.com/philips-software/amp-embedded-infra-lib/issues/1380)) ([ace9ea0](https://github.com/philips-software/amp-embedded-infra-lib/commit/ace9ea0515f538acf38685cf2c80ac46998ae490)), refs [#1379](https://github.com/philips-software/amp-embedded-infra-lib/issues/1379)
* **infra/util:** Honour pos2 in BoundedString::replace with a substring of another string ([#1386](https://github.com/philips-software/amp-embedded-infra-lib/issues/1386)) ([aefa4e9](https://github.com/philips-software/amp-embedded-infra-lib/commit/aefa4e99b915a5a1fafaec456e5c1d6d47bc072b)), refs [#1385](https://github.com/philips-software/amp-embedded-infra-lib/issues/1385)
* **infra/util:** Make SharedPtr reference counts atomic ([#1467](https://github.com/philips-software/amp-embedded-infra-lib/issues/1467)) ([e866f35](https://github.com/philips-software/amp-embedded-infra-lib/commit/e866f35b4bb49275bca4d8ad67a9069016465450))
* **infra/util:** Reject an oversized swap in BoundedDeque and BoundedString ([#1336](https://github.com/philips-software/amp-embedded-infra-lib/issues/1336)) ([ebcf1d0](https://github.com/philips-software/amp-embedded-infra-lib/commit/ebcf1d0d9fcec2be6fa445918bff996bc757dae2)), refs [#1332](https://github.com/philips-software/amp-embedded-infra-lib/issues/1332)
* Link TLS connectors before connecting them ([#1442](https://github.com/philips-software/amp-embedded-infra-lib/issues/1442)) ([d40259c](https://github.com/philips-software/amp-embedded-infra-lib/commit/d40259c72ab1ed3b275fadbb579d77bcd6bf4416))
* Missing yield call when resuming EventDispatcher with FreeRTOS ([#1360](https://github.com/philips-software/amp-embedded-infra-lib/issues/1360)) ([2fcedbf](https://github.com/philips-software/amp-embedded-infra-lib/commit/2fcedbf8fdd88ff28a0a834e3f1dd39819588a2e))
* Prevent configuration store operation ID reuse and out-of-order completion ([#1370](https://github.com/philips-software/amp-embedded-infra-lib/issues/1370)) ([ca66125](https://github.com/philips-software/amp-embedded-infra-lib/commit/ca661254e14e454e8d7c3531867357b3760eb1f5))
* Release the encoded size actually received for buffered Sesame ([#1427](https://github.com/philips-software/amp-embedded-infra-lib/issues/1427)) ([1a94bb9](https://github.com/philips-software/amp-embedded-infra-lib/commit/1a94bb98da25e55ca33e96c394a3b3c0d3b61059))
* Report time unavailable when sntp client cannot allocate a datagram exchange ([#1435](https://github.com/philips-software/amp-embedded-infra-lib/issues/1435)) ([f30f2db](https://github.com/philips-software/amp-embedded-infra-lib/commit/f30f2db72f9022d725e2b797f84554cd905c311d))
* **services/ble:** Return the identity address as advertising address in standby ([#1471](https://github.com/philips-software/amp-embedded-infra-lib/issues/1471)) ([7928cf5](https://github.com/philips-software/amp-embedded-infra-lib/commit/7928cf5eca74fd2ff93591eea98092078121a373))
* **services/nimble:** Guard GATT data queue with a single mutex ([#1474](https://github.com/philips-software/amp-embedded-infra-lib/issues/1474)) ([0f68c12](https://github.com/philips-software/amp-embedded-infra-lib/commit/0f68c1280b97e86422c3e467cc533b52afb91790))
* Sesame/echo receive deadlock on sliced messages ([#1327](https://github.com/philips-software/amp-embedded-infra-lib/issues/1327)) ([9211763](https://github.com/philips-software/amp-embedded-infra-lib/commit/92117636c5cbf1dbc9a016c4a52e2062e83b82de))
* Session ticket not resumed due to unavailable ntp time service ([#1411](https://github.com/philips-software/amp-embedded-infra-lib/issues/1411)) ([ecadb18](https://github.com/philips-software/amp-embedded-infra-lib/commit/ecadb180075a03b7195299dc7b24dc9a72acf525))
* Windows network race condition: defer FD_CLOSE until data drained ([#1254](https://github.com/philips-software/amp-embedded-infra-lib/issues/1254)) ([2568e6c](https://github.com/philips-software/amp-embedded-infra-lib/commit/2568e6c9ad9f3c7047805ab2954c0c2923853a19))

## [9.1.0](https://github.com/philips-software/amp-embedded-infra-lib/compare/v9.0.0...v9.1.0) (2026-05-26)


### Features

* Add 'infra::dec' to 'OutputStream' ([#1184](https://github.com/philips-software/amp-embedded-infra-lib/issues/1184)) ([40708f9](https://github.com/philips-software/amp-embedded-infra-lib/commit/40708f968dec9cb6c544fc5b655d1a142078e9f5))
* Add EcSecP256r1PublicKey ([#1195](https://github.com/philips-software/amp-embedded-infra-lib/issues/1195)) ([30931d5](https://github.com/philips-software/amp-embedded-infra-lib/commit/30931d56cb46e66116d5bbc91fcb56866bd71dfa))
* Add flushable StreamWriter ([#1116](https://github.com/philips-software/amp-embedded-infra-lib/issues/1116)) ([74c80ee](https://github.com/philips-software/amp-embedded-infra-lib/commit/74c80eeb311a7da2870aec8587393c0dcac90149))
* Add HttpClient attached guard for status available ([#1139](https://github.com/philips-software/amp-embedded-infra-lib/issues/1139)) ([cfed7f2](https://github.com/philips-software/amp-embedded-infra-lib/commit/cfed7f2ad7d7dd3087e5be396a78478e14d87a33))
* Add MacResolver interface and lwIP implementation ([#1175](https://github.com/philips-software/amp-embedded-infra-lib/issues/1175)) ([e8c4483](https://github.com/philips-software/amp-embedded-infra-lib/commit/e8c448300088a06a958b81b039fdee1b554f37f3))
* Add precision for strings in printfAdapter ([#1141](https://github.com/philips-software/amp-embedded-infra-lib/issues/1141)) ([d2ae465](https://github.com/philips-software/amp-embedded-infra-lib/commit/d2ae4652927524cb491fc8ce09388aeec592c69e))
* Add SmiBus interface, SmiPhy, and SmiPhyLinkMonitor ([#1200](https://github.com/philips-software/amp-embedded-infra-lib/issues/1200)) ([5b8d62c](https://github.com/philips-software/amp-embedded-infra-lib/commit/5b8d62c0a7103e961d588abb62ebec92f657a311))
* Add tracer classes that only trace the name of the service and method ([#1217](https://github.com/philips-software/amp-embedded-infra-lib/issues/1217)) ([fa5b6ae](https://github.com/philips-software/amp-embedded-infra-lib/commit/fa5b6aea6949e5add7ad0a9afdd5ac9fe20aa682))
* Add TracerWithPrefix ([#1209](https://github.com/philips-software/amp-embedded-infra-lib/issues/1209)) ([86de861](https://github.com/philips-software/amp-embedded-infra-lib/commit/86de861641fb98708b3acb5b22edc79ac00a66ee))
* Adding displaypasskey to gapproto ([#1192](https://github.com/philips-software/amp-embedded-infra-lib/issues/1192)) ([90e3100](https://github.com/philips-software/amp-embedded-infra-lib/commit/90e3100817b7a075811426be8da0d85649d6f944))
* Allow constexpr BoundedString without explicit size ([#1149](https://github.com/philips-software/amp-embedded-infra-lib/issues/1149)) ([eb50c72](https://github.com/philips-software/amp-embedded-infra-lib/commit/eb50c724391b560607345364f99af03c4dd88723))
* Flash echo homogeneous sequential proxy ([#1212](https://github.com/philips-software/amp-embedded-infra-lib/issues/1212)) ([1130e61](https://github.com/philips-software/amp-embedded-infra-lib/commit/1130e61bd3065460885cf1480c3db39f03a27739))
* Harden Echo RequestSend against multiple calls before granted ([#1167](https://github.com/philips-software/amp-embedded-infra-lib/issues/1167)) ([63b95d9](https://github.com/philips-software/amp-embedded-infra-lib/commit/63b95d9243b274f70c204737fb9bd9a328923b1a))
* Hold init response in sesame until confirmed ([#1158](https://github.com/philips-software/amp-embedded-infra-lib/issues/1158)) ([2e1d898](https://github.com/philips-software/amp-embedded-infra-lib/commit/2e1d898fdc5f835421c4311dc1e9e3012253a70b))
* Log and aborting with enum now supports integers ([#1186](https://github.com/philips-software/amp-embedded-infra-lib/issues/1186)) ([ea8cd4b](https://github.com/philips-software/amp-embedded-infra-lib/commit/ea8cd4b8f5a80608060a51f5e1fc78f31931be88))
* Make Crc methods constexpr for improved compile-time evaluation ([#1153](https://github.com/philips-software/amp-embedded-infra-lib/issues/1153)) ([9580b15](https://github.com/philips-software/amp-embedded-infra-lib/commit/9580b15c4241fec2bb068cf164c45d3589ac13ec))
* Refactor LogAndAbortTracer to add flushing ([#1148](https://github.com/philips-software/amp-embedded-infra-lib/issues/1148)) ([b127c70](https://github.com/philips-software/amp-embedded-infra-lib/commit/b127c70af147c4e17c32c960e0896243da02ab07))
* Report integrity error if suspected incomplete message is not followed by an init ([#1161](https://github.com/philips-software/amp-embedded-infra-lib/issues/1161)) ([ead7946](https://github.com/philips-software/amp-embedded-infra-lib/commit/ead7946903938201413a480be0778ce3447ad5a2))
* Sequential requests on flash over echo ([#1211](https://github.com/philips-software/amp-embedded-infra-lib/issues/1211)) ([8c786a6](https://github.com/philips-software/amp-embedded-infra-lib/commit/8c786a6277c59c5e7ab6ac00b407b313a65d2763))
* Support independent dual-stack endpoints in BonjourServer ([#1169](https://github.com/philips-software/amp-embedded-infra-lib/issues/1169)) ([7a339ef](https://github.com/philips-software/amp-embedded-infra-lib/commit/7a339efff25c65cd01d7c9d474b2b85b2bb99dbb))
* Version exchange in sesame init/init response ([#1164](https://github.com/philips-software/amp-embedded-infra-lib/issues/1164)) ([ccdf2e6](https://github.com/philips-software/amp-embedded-infra-lib/commit/ccdf2e6cc408276736ac9d7c57cbd8424415e47b))


### Bug Fixes

* Destruction of EchoOnStreams with buffered data must not crash ([#1146](https://github.com/philips-software/amp-embedded-infra-lib/issues/1146)) ([e3dea07](https://github.com/philips-software/amp-embedded-infra-lib/commit/e3dea07304c18374ffd4d8775c764d2808203e10))
* Disabling cmake variable EMIL_ENABLE_TRACING not fully disabling tracer ([#1178](https://github.com/philips-software/amp-embedded-infra-lib/issues/1178)) ([64c94d3](https://github.com/philips-software/amp-embedded-infra-lib/commit/64c94d30a7c996455b9c008263db78972dfa6478))
* Event dispatcher on bsd not idling ([#1138](https://github.com/philips-software/amp-embedded-infra-lib/issues/1138)) ([856010b](https://github.com/philips-software/amp-embedded-infra-lib/commit/856010bc3aa81078d4fee69aea4941992d78f706))
* First initialize EchoOnStreams, then observers ([#1210](https://github.com/philips-software/amp-embedded-infra-lib/issues/1210)) ([b195a3b](https://github.com/philips-software/amp-embedded-infra-lib/commit/b195a3beb383ac5d193743b7ef5005b4a159f67b))
* FlashEcho can be stopped immediately when waiting for echo request ([43cf133](https://github.com/philips-software/amp-embedded-infra-lib/commit/43cf133b50c115fd2ba6e58e737fc52718d1aef6))
* FlashEcho can be stopped immediately when waiting for echo request ([#1143](https://github.com/philips-software/amp-embedded-infra-lib/issues/1143)) ([43cf133](https://github.com/philips-software/amp-embedded-infra-lib/commit/43cf133b50c115fd2ba6e58e737fc52718d1aef6))
* Imbalanced window sizes resulted in a crash ([#1179](https://github.com/philips-software/amp-embedded-infra-lib/issues/1179)) ([14b20a7](https://github.com/philips-software/amp-embedded-infra-lib/commit/14b20a7a70856d43afc5075d3748cdf820d298d3))
* In EchoPolicyDiffieHellman, distinguish between Initialized and Reset + Initialized ([#1216](https://github.com/philips-software/amp-embedded-infra-lib/issues/1216)) ([f4650bc](https://github.com/philips-software/amp-embedded-infra-lib/commit/f4650bc03877a595634d26b39fd6a690f5a417e2))
* Really_assert_with_msg not respecting selected file logging options ([#1194](https://github.com/philips-software/amp-embedded-infra-lib/issues/1194)) ([a58c24a](https://github.com/philips-software/amp-embedded-infra-lib/commit/a58c24a9a8bc82e3209f781cb9ef13f383e520a4))
* Resetting sesame crashed while erasing from empty data ([#1189](https://github.com/philips-software/amp-embedded-infra-lib/issues/1189)) ([eb56351](https://github.com/philips-software/amp-embedded-infra-lib/commit/eb563513989a03ed3123f4bace7f7241af7bb652))
* Text output stream width not being reset ([#1170](https://github.com/philips-software/amp-embedded-infra-lib/issues/1170)) ([fc57d81](https://github.com/philips-software/amp-embedded-infra-lib/commit/fc57d813ff64c291ec346336ed9e6c575e1ec9ef))
* TimerService recompute of next trigger on timer update ([#1165](https://github.com/philips-software/amp-embedded-infra-lib/issues/1165)) ([7c22939](https://github.com/philips-software/amp-embedded-infra-lib/commit/7c2293981534356e6255f71255ff9167af332dde))
* Update .mega-linter.yml to fix zizmor and osv-scanner failures ([d0096a5](https://github.com/philips-software/amp-embedded-infra-lib/commit/d0096a57d5a8170f133577d567e264aa882ee3b2))
* When EchoPolicyDiffieHellman is initialized, it should not cancel a previous request ([#1214](https://github.com/philips-software/amp-embedded-infra-lib/issues/1214)) ([b4edf7b](https://github.com/philips-software/amp-embedded-infra-lib/commit/b4edf7b27fc29c4b70b2c26fe1a7ff5da160d14e))

## [9.0.0](https://github.com/philips-software/amp-embedded-infra-lib/compare/v8.0.0...v9.0.0) (2026-03-13)


### ⚠ BREAKING CHANGES

* refactor gap peripheral service ([#1083](https://github.com/philips-software/amp-embedded-infra-lib/issues/1083))
* use 96-bit IV for aes-gcm in SesameSecured ([#1087](https://github.com/philips-software/amp-embedded-infra-lib/issues/1087))

### Features

* Add GetState to Gap.proto ECHO service ([#1126](https://github.com/philips-software/amp-embedded-infra-lib/issues/1126)) ([056441b](https://github.com/philips-software/amp-embedded-infra-lib/commit/056441b4ef18447ec9c6363cef2bd9a86adda767))
* Add missing http error codes ([#1097](https://github.com/philips-software/amp-embedded-infra-lib/issues/1097)) ([6a5fefb](https://github.com/philips-software/amp-embedded-infra-lib/commit/6a5fefb0210e83706472343f5df345e173384078))
* Add optional data to the input command ([#1123](https://github.com/philips-software/amp-embedded-infra-lib/issues/1123)) ([929ed0a](https://github.com/philips-software/amp-embedded-infra-lib/commit/929ed0a438336b56a651544d033189020dd066fd))
* Add PopInto method to CyclicBuffer ([#1078](https://github.com/philips-software/amp-embedded-infra-lib/issues/1078)) ([40f3288](https://github.com/philips-software/amp-embedded-infra-lib/commit/40f3288fd750d8c942dd723c8a2cee6f846bd2de))
* Add really_assert_with_msg ([#1084](https://github.com/philips-software/amp-embedded-infra-lib/issues/1084)) ([55fbd0a](https://github.com/philips-software/amp-embedded-infra-lib/commit/55fbd0a85fc2b421cc466546716728811ce68b4f))
* Add services/util/FlashEcho ([#1068](https://github.com/philips-software/amp-embedded-infra-lib/issues/1068)) ([f38e0ac](https://github.com/philips-software/amp-embedded-infra-lib/commit/f38e0ac947cf81a1d48ffd79b079ac3f8c20ccac))
* Add Stop to FlashEcho ([#1071](https://github.com/philips-software/amp-embedded-infra-lib/issues/1071)) ([b586fe3](https://github.com/philips-software/amp-embedded-infra-lib/commit/b586fe3ea1aabc60935a1c366b310ffc715c622b))
* Add support for std::filesystem::path in TextOutputStream ([#1089](https://github.com/philips-software/amp-embedded-infra-lib/issues/1089)) ([ca24eb5](https://github.com/philips-software/amp-embedded-infra-lib/commit/ca24eb5e49063cfd34313f7be7306995fbfbfef3))
* Add SynchronousFlashAligner implementation ([#1104](https://github.com/philips-software/amp-embedded-infra-lib/issues/1104)) ([a48ca14](https://github.com/philips-software/amp-embedded-infra-lib/commit/a48ca14da65b246b45d430d7c783e7c42d5da1db))
* Allow GlobalTracer to be cleared ([#1095](https://github.com/philips-software/amp-embedded-infra-lib/issues/1095)) ([ab2aff5](https://github.com/philips-software/amp-embedded-infra-lib/commit/ab2aff528622204801f38150521b892f7acba884))
* Clear global tracer when destructing TracerOnIoOutputInfrastructure ([#1095](https://github.com/philips-software/amp-embedded-infra-lib/issues/1095)) ([ab2aff5](https://github.com/philips-software/amp-embedded-infra-lib/commit/ab2aff528622204801f38150521b892f7acba884))
* Consolidate GapState to match echo proto ([#1129](https://github.com/philips-software/amp-embedded-infra-lib/issues/1129)) ([b19579b](https://github.com/philips-software/amp-embedded-infra-lib/commit/b19579b91d0e9a64632b30c48d7baa5fd785d25d))
* Constexpr MemoryRange and BoundedConstString ([#1077](https://github.com/philips-software/amp-embedded-infra-lib/issues/1077)) ([0839180](https://github.com/philips-software/amp-embedded-infra-lib/commit/0839180981f053fc2ffdef2e3db1ca6fff797796))
* Echo error policy that only warns ([#1117](https://github.com/philips-software/amp-embedded-infra-lib/issues/1117)) ([11ce0fb](https://github.com/philips-software/amp-embedded-infra-lib/commit/11ce0fbdcf8c0129bad03dfef651fd4f8190062a))
* Expand proxy creator base class to allow creating external ([#1113](https://github.com/philips-software/amp-embedded-infra-lib/issues/1113)) ([ee95de6](https://github.com/philips-software/amp-embedded-infra-lib/commit/ee95de65b10d12489446da84042400a21f9672bb))
* Improve UartUnix read behaviour by reducing the read timeout and increasing read buffer size ([#1096](https://github.com/philips-software/amp-embedded-infra-lib/issues/1096)) ([957e1b9](https://github.com/philips-software/amp-embedded-infra-lib/commit/957e1b98fc42c7b7420b3fb30df796493df6add0))
* Mtu exchange interface update ([#1036](https://github.com/philips-software/amp-embedded-infra-lib/issues/1036)) ([0d8f096](https://github.com/philips-software/amp-embedded-infra-lib/commit/0d8f096330aca30e935f84caf6b3c76c176cec34))
* Prevent recursive logging abort calls ([#1074](https://github.com/philips-software/amp-embedded-infra-lib/issues/1074)) ([0ae51ac](https://github.com/philips-software/amp-embedded-infra-lib/commit/0ae51ac75346f4a11ef594014c1f6dcfa3a45122))
* Refactor gap peripheral service ([#1083](https://github.com/philips-software/amp-embedded-infra-lib/issues/1083)) ([3e8c702](https://github.com/philips-software/amp-embedded-infra-lib/commit/3e8c7028b528e1a11e1793013dc1268183d0b5fc))
* Specialized variants of LOG_AND_ABORT ([#1105](https://github.com/philips-software/amp-embedded-infra-lib/issues/1105)) ([bcb5854](https://github.com/philips-software/amp-embedded-infra-lib/commit/bcb58544b493ae12f1215b565acfb0bd73f2295c))
* Use 96-bit IV for aes-gcm in SesameSecured ([#1087](https://github.com/philips-software/amp-embedded-infra-lib/issues/1087)) ([dc1e47b](https://github.com/philips-software/amp-embedded-infra-lib/commit/dc1e47bba4618d26fe90445cb3cc17dd1577e288))


### Bug Fixes

* Do not report integrity failed on a truncated message, which may be the result of a reboot of the peer ([#1072](https://github.com/philips-software/amp-embedded-infra-lib/issues/1072)) ([42c3ad5](https://github.com/philips-software/amp-embedded-infra-lib/commit/42c3ad53076691f6a49e4ea96e2fa5a283561a1c))
* Fixed race condition when stopping BufferedSerialCommunicationOnUnbuffered ([#1092](https://github.com/philips-software/amp-embedded-infra-lib/issues/1092)) ([f9f1000](https://github.com/philips-software/amp-embedded-infra-lib/commit/f9f10006807acc0318b5de92ab9f337b8f6700d8))
* New session ticket during try send results in tls write failure ([#1101](https://github.com/philips-software/amp-embedded-infra-lib/issues/1101)) ([43e8127](https://github.com/philips-software/amp-embedded-infra-lib/commit/43e812721c72cad05019d8b9460fe6027dbf9cc1))
* Really_assert_with_msg with no abort logging enabled ([#1106](https://github.com/philips-software/amp-embedded-infra-lib/issues/1106)) ([15405f6](https://github.com/philips-software/amp-embedded-infra-lib/commit/15405f6c0b2f9318f4bc0584bb2786a62b1c3db6))
* Sesame: double buffer incoming messages so that window releases are always processed ([#1103](https://github.com/philips-software/amp-embedded-infra-lib/issues/1103)) ([26e611f](https://github.com/philips-software/amp-embedded-infra-lib/commit/26e611f3d7cbe07b1c7b1819059cb84748d82fbf))
* Standard include directories in Windows toolchain file ([#1091](https://github.com/philips-software/amp-embedded-infra-lib/issues/1091)) ([135c95f](https://github.com/philips-software/amp-embedded-infra-lib/commit/135c95f8e2fe2ecc47005e3d36bf129b67cb0340))
* Truncated service forwarding ([#1107](https://github.com/philips-software/amp-embedded-infra-lib/issues/1107)) ([eb7ca3b](https://github.com/philips-software/amp-embedded-infra-lib/commit/eb7ca3b723ad2854fa37a1c844c419c0a2d06aba))

## [8.0.0](https://github.com/philips-software/amp-embedded-infra-lib/compare/v7.2.0...v8.0.0) (2026-01-16)


### ⚠ BREAKING CHANGES

* removed Optional.hpp ([#1062](https://github.com/philips-software/amp-embedded-infra-lib/issues/1062))
* removed Variant.hpp ([#1062](https://github.com/philips-software/amp-embedded-infra-lib/issues/1062))
* deprecate infra::Optional ([#981](https://github.com/philips-software/amp-embedded-infra-lib/issues/981))

### Features

* Aborts can opt-in to also log file path or name ([#1058](https://github.com/philips-software/amp-embedded-infra-lib/issues/1058)) ([4de1566](https://github.com/philips-software/amp-embedded-infra-lib/commit/4de1566117c74ca2c56d58ef74250a755ffaf71f))
* Add ChipSelectObserver and -Subject interfaces in SPI ([#1011](https://github.com/philips-software/amp-embedded-infra-lib/issues/1011)) ([ec4194b](https://github.com/philips-software/amp-embedded-infra-lib/commit/ec4194b1e6438dfa6b82f145d7a1afab796f5305))
* Add handling for ambiguous method calls in Console service ([#1041](https://github.com/philips-software/amp-embedded-infra-lib/issues/1041)) ([b978fac](https://github.com/philips-software/amp-embedded-infra-lib/commit/b978facccb37a6104be989ae2770c775ca4a6e1f))
* Add IntegrityObserver for SesameSecured ([#968](https://github.com/philips-software/amp-embedded-infra-lib/issues/968)) ([052a8da](https://github.com/philips-software/amp-embedded-infra-lib/commit/052a8da40f4e8a156a7a42169e1645bedb234fbd))
* Add MakeConstRange which returns a MemoryRange&lt;const T&gt; ([#891](https://github.com/philips-software/amp-embedded-infra-lib/issues/891)) ([72a8a2c](https://github.com/philips-software/amp-embedded-infra-lib/commit/72a8a2c67803912c9d9232b57b0d6c4998b1b0de))
* Add Out Of Band support on BLE ([#872](https://github.com/philips-software/amp-embedded-infra-lib/issues/872)) ([1de8dcb](https://github.com/philips-software/amp-embedded-infra-lib/commit/1de8dcbd58066c628ec30dc0fd2ecfee428b3d6b))
* Add secure sesame to echo console ([#877](https://github.com/philips-software/amp-embedded-infra-lib/issues/877)) ([7734960](https://github.com/philips-software/amp-embedded-infra-lib/commit/7734960b36349dedea653e5851dbf588bd3367a7))
* Add SeggerRTT on SerialCommunication ([#886](https://github.com/philips-software/amp-embedded-infra-lib/issues/886)) ([f4de93c](https://github.com/philips-software/amp-embedded-infra-lib/commit/f4de93c71078a0d5e89ff87aa452faed57a16125))
* Add services/util/FlashDelegate ([#862](https://github.com/philips-software/amp-embedded-infra-lib/issues/862)) ([e69458d](https://github.com/philips-software/amp-embedded-infra-lib/commit/e69458d6c06144b553e1e996f4115c72af572c93))
* Add sesame_key_generator ([#870](https://github.com/philips-software/amp-embedded-infra-lib/issues/870)) ([1c97c6f](https://github.com/philips-software/amp-embedded-infra-lib/commit/1c97c6f3ff4314c24e2f659517faee7421127c91))
* Add status parameter to gatt client notifications, discovery and characteristic callbacks  ([#956](https://github.com/philips-software/amp-embedded-infra-lib/issues/956)) ([45e1f5d](https://github.com/philips-software/amp-embedded-infra-lib/commit/45e1f5d94a2fcd1c4f66f949064a1a34be060fd4))
* Automatically enable coverage for all targets excluding test targets ([#897](https://github.com/philips-software/amp-embedded-infra-lib/issues/897)) ([9607adf](https://github.com/philips-software/amp-embedded-infra-lib/commit/9607adf1d762c1e75321919bda32e4b21065c90f))
* Deprecate infra::Optional ([#981](https://github.com/philips-software/amp-embedded-infra-lib/issues/981)) ([aa01db0](https://github.com/philips-software/amp-embedded-infra-lib/commit/aa01db06f02d8e2958dfb65702d5034537508bf2))
* Extend ble gatt server interface to add characteristic descriptors ([#958](https://github.com/philips-software/amp-embedded-infra-lib/issues/958)) ([804b28c](https://github.com/philips-software/amp-embedded-infra-lib/commit/804b28cf6471d67807e7fbe74b66412f66db83d4))
* Extend the ble gap advertisement formatter with the option to add the appearance value ([#960](https://github.com/philips-software/amp-embedded-infra-lib/issues/960)) ([a17fb55](https://github.com/philips-software/amp-embedded-infra-lib/commit/a17fb5539ca04aca2fc5dbafe560b634090aeb11))
* Extended addressing on flash spi ([#895](https://github.com/philips-software/amp-embedded-infra-lib/issues/895)) ([07b25da](https://github.com/philips-software/amp-embedded-infra-lib/commit/07b25da87812717555d17e5a5d1ee645aa6426d6))
* Get IPv6 link local address from Lightweight IP stack ([#948](https://github.com/philips-software/amp-embedded-infra-lib/issues/948)) ([6b4efe7](https://github.com/philips-software/amp-embedded-infra-lib/commit/6b4efe77e685051049593ff04359d17f31a3f152))
* Implement I2C error handling policy ([#994](https://github.com/philips-software/amp-embedded-infra-lib/issues/994)) ([2c26042](https://github.com/philips-software/amp-embedded-infra-lib/commit/2c260424bb9e220a8ccc9a4ea43ec7154cfd2eb0))
* Implement LOG_AND_ABORT ([#1057](https://github.com/philips-software/amp-embedded-infra-lib/issues/1057)) ([8613f70](https://github.com/philips-software/amp-embedded-infra-lib/commit/8613f70acdb5c346071e53e0cdec3bf72def8e9b))
* Include MtuExchange in claiming operations ([#921](https://github.com/philips-software/amp-embedded-infra-lib/issues/921)) ([3625d29](https://github.com/philips-software/amp-embedded-infra-lib/commit/3625d29e70a9bfbd68fc4ab2dbc5e7f7763c37aa))
* Optional deep power down for FlashSpi ([#1001](https://github.com/philips-software/amp-embedded-infra-lib/issues/1001)) ([f9002a7](https://github.com/philips-software/amp-embedded-infra-lib/commit/f9002a73e9f8361a8a7d429b95124f8f58c0ea21))
* Refactor gatt client interface to take handle directly ([#950](https://github.com/philips-software/amp-embedded-infra-lib/issues/950)) ([9d3718f](https://github.com/philips-software/amp-embedded-infra-lib/commit/9d3718fe966a1b4308b1f7ee4deb572958733cf9))
* Removed Optional.hpp ([#1062](https://github.com/philips-software/amp-embedded-infra-lib/issues/1062)) ([67ce17f](https://github.com/philips-software/amp-embedded-infra-lib/commit/67ce17f8b063b7c9e1d0117b4d3d824d71d122d5))
* Removed Variant.hpp ([#1062](https://github.com/philips-software/amp-embedded-infra-lib/issues/1062)) ([67ce17f](https://github.com/philips-software/amp-embedded-infra-lib/commit/67ce17f8b063b7c9e1d0117b4d3d824d71d122d5))
* Rename Pair to PairAndBond ([#907](https://github.com/philips-software/amp-embedded-infra-lib/issues/907)) ([a9df781](https://github.com/philips-software/amp-embedded-infra-lib/commit/a9df7814a220f71228b4e7ea2e3821488a806626))


### Bug Fixes

* Callback calls after object destruction ([#1044](https://github.com/philips-software/amp-embedded-infra-lib/issues/1044)) ([eda0964](https://github.com/philips-software/amp-embedded-infra-lib/commit/eda09647446baea1a96017675e09e654c23bee9d))
* Checking for done in connections ([#1005](https://github.com/philips-software/amp-embedded-infra-lib/issues/1005)) ([4494b45](https://github.com/philips-software/amp-embedded-infra-lib/commit/4494b45f8c157964346a60a45e76a83e48640e44))
* Claiming gatt client adaptor shall release claimer on disconnect ([#961](https://github.com/philips-software/amp-embedded-infra-lib/issues/961)) ([7e1253e](https://github.com/philips-software/amp-embedded-infra-lib/commit/7e1253e939d468d3361b5e7707f9319395b4c19c))
* Claiming gatt client WriteWithoutResponse crash during Read ([#950](https://github.com/philips-software/amp-embedded-infra-lib/issues/950)) ([9d3718f](https://github.com/philips-software/amp-embedded-infra-lib/commit/9d3718fe966a1b4308b1f7ee4deb572958733cf9))
* Double request send on quick reinitialization of sesame dhke ([#1064](https://github.com/philips-software/amp-embedded-infra-lib/issues/1064)) ([a72c633](https://github.com/philips-software/amp-embedded-infra-lib/commit/a72c63326e16d64c9933ab56771e540a855f98ea))
* Double request send on quick reinitialization of sesame diffie hellman ([a72c633](https://github.com/philips-software/amp-embedded-infra-lib/commit/a72c63326e16d64c9933ab56771e540a855f98ea))
* Error message for tcp connection failure. ([#991](https://github.com/philips-software/amp-embedded-infra-lib/issues/991)) ([6201de1](https://github.com/philips-software/amp-embedded-infra-lib/commit/6201de1b0c9376722f2b40c7adb27ecf80f15d37))
* Fix cucumber wire protocol controller class ([#911](https://github.com/philips-software/amp-embedded-infra-lib/issues/911)) ([6d4cdc1](https://github.com/philips-software/amp-embedded-infra-lib/commit/6d4cdc1c16ce5b7b396d84700f30661835a928a6))
* Fix CucumberStepStorage (variable type) ([#906](https://github.com/philips-software/amp-embedded-infra-lib/issues/906)) ([d84e761](https://github.com/philips-software/amp-embedded-infra-lib/commit/d84e7618dad5a7c7bdd6ca9f57b1d0bfe34a2c28))
* Fix forwarding of long echo messages ([#1051](https://github.com/philips-software/amp-embedded-infra-lib/issues/1051)) ([8d85c6a](https://github.com/philips-software/amp-embedded-infra-lib/commit/8d85c6a4b58eaa2688f0c497d071bc386ad383e2))
* Fixed race condition in EchoOnStreams ([#875](https://github.com/philips-software/amp-embedded-infra-lib/issues/875)) ([45bec54](https://github.com/philips-software/amp-embedded-infra-lib/commit/45bec543da20b544b6dbdaf1102a7d3082a4cf2e))
* Formatter access operator for a FormatHelper object ([#947](https://github.com/philips-software/amp-embedded-infra-lib/issues/947)) ([78b011d](https://github.com/philips-software/amp-embedded-infra-lib/commit/78b011d08f502bffc89541dbe9b5e62a347e05bf))
* Handle all negative result from fcntl in SetNonBlocking ([#988](https://github.com/philips-software/amp-embedded-infra-lib/issues/988)) ([4d2bf45](https://github.com/philips-software/amp-embedded-infra-lib/commit/4d2bf454172b75fc5d57e8da4b45a034f4ef5190))
* Handling of multiple LWIP buffers ([#1015](https://github.com/philips-software/amp-embedded-infra-lib/issues/1015)) ([5852f5b](https://github.com/philips-software/amp-embedded-infra-lib/commit/5852f5b36461fd383ec0ae96898e0214a6936f26))
* Implement retry mechanism for Gatt WriteWithoutResponse ([#930](https://github.com/philips-software/amp-embedded-infra-lib/issues/930)) ([2d28d93](https://github.com/philips-software/amp-embedded-infra-lib/commit/2d28d93419522523df1b95af807e34a4ee43ee56))
* Initialize signer in TracingEchoOnSesameSecuredDiffieHellman ([#951](https://github.com/philips-software/amp-embedded-infra-lib/issues/951)) ([8929233](https://github.com/philips-software/amp-embedded-infra-lib/commit/89292335fa091e18c302a49369b0198e0b88cf50))
* Initialize storage before using in EchoOnSesame ([#892](https://github.com/philips-software/amp-embedded-infra-lib/issues/892)) ([95a39d1](https://github.com/philips-software/amp-embedded-infra-lib/commit/95a39d18be3de1c595dbdb3b631039f4390b17dc))
* Keep ConnectionBsd alive when there is a stream reader active ([#983](https://github.com/philips-software/amp-embedded-infra-lib/issues/983)) ([ff57c4b](https://github.com/philips-software/amp-embedded-infra-lib/commit/ff57c4bc10b9959fb2c1cceaf95ddedf11ff68d9))
* Really_assert that hostname is '\0' terminated ([#984](https://github.com/philips-software/amp-embedded-infra-lib/issues/984)) ([9474d4c](https://github.com/philips-software/amp-embedded-infra-lib/commit/9474d4ce94989ff5366825ca98dc7cf673ca1c6c))
* Remove claiming from writeworesponse ([#874](https://github.com/philips-software/amp-embedded-infra-lib/issues/874)) ([9fa0a4f](https://github.com/philips-software/amp-embedded-infra-lib/commit/9fa0a4f22b3c951a6a512683282c7ea1a36ef349))
* Serialcommunication stop ([#1061](https://github.com/philips-software/amp-embedded-infra-lib/issues/1061)) ([2e785d3](https://github.com/philips-software/amp-embedded-infra-lib/commit/2e785d33ad975bff43306b72ea6a88d778776422))
* Service forwarder transfer ([#928](https://github.com/philips-software/amp-embedded-infra-lib/issues/928)) ([89b41ac](https://github.com/philips-software/amp-embedded-infra-lib/commit/89b41ac347f5c97b4d8f2dd60544483726d59b9f))
* Sesame secure: first hash data before signing ([#931](https://github.com/philips-software/amp-embedded-infra-lib/issues/931)) ([1c215cf](https://github.com/philips-software/amp-embedded-infra-lib/commit/1c215cf95198195e4a59b633d0fbe448d24b6733))
* Session resumption with tls 1.3 ([#937](https://github.com/philips-software/amp-embedded-infra-lib/issues/937)) ([4ecfa56](https://github.com/philips-software/amp-embedded-infra-lib/commit/4ecfa560851117639ea76e07d33d7b39e2094b1d))
* Several fixes for mDNS, SingleConnectionListener, ECHO ([#1046](https://github.com/philips-software/amp-embedded-infra-lib/issues/1046)) ([d73a5b1](https://github.com/philips-software/amp-embedded-infra-lib/commit/d73a5b1b107f3f46ad99317dd0c226c5f22060a2))
* Unintentional release of claim in `ClaimingGattClientAdapter::WriteWithoutResponse` ([#950](https://github.com/philips-software/amp-embedded-infra-lib/issues/950)) ([9d3718f](https://github.com/philips-software/amp-embedded-infra-lib/commit/9d3718fe966a1b4308b1f7ee4deb572958733cf9))
* Update advertisement data size with reasoning ([#940](https://github.com/philips-software/amp-embedded-infra-lib/issues/940)) ([2f853c5](https://github.com/philips-software/amp-embedded-infra-lib/commit/2f853c5ded3c5153609ba603d6f63f3797dfa26b))
* When detaching cancel timeout timer ([#871](https://github.com/philips-software/amp-embedded-infra-lib/issues/871)) ([d59e82d](https://github.com/philips-software/amp-embedded-infra-lib/commit/d59e82d0bea34b142cdb9c6d73704b0c61640a99))
* When releasing web socket stream, more data must result in DataReceived() ([#1045](https://github.com/philips-software/amp-embedded-infra-lib/issues/1045)) ([7b3044e](https://github.com/philips-software/amp-embedded-infra-lib/commit/7b3044eedcc65598b3f6df89f204d9a69895df39))
* When UartUnix is destroyed receivedData is still called on read thread ([#863](https://github.com/philips-software/amp-embedded-infra-lib/issues/863)) ([f3adb96](https://github.com/philips-software/amp-embedded-infra-lib/commit/f3adb96e273868d4b8b772b5135178cb0bba7c88))
* Wrong type in ConnectionFactoryLwIp WithFixedAllocator ([#909](https://github.com/philips-software/amp-embedded-infra-lib/issues/909)) ([35c0550](https://github.com/philips-software/amp-embedded-infra-lib/commit/35c0550b1fc387134e766d0a7244890d7997f5fe))

## [7.2.0](https://github.com/philips-software/amp-embedded-infra-lib/compare/v7.1.0...v7.2.0) (2025-04-28)


### Features

* Add address type and rssi to discovered device ([#822](https://github.com/philips-software/amp-embedded-infra-lib/issues/822)) ([2e0b3ec](https://github.com/philips-software/amp-embedded-infra-lib/commit/2e0b3ecac46240163795b4cdac69d48423b8de69))
* Add AreAnyBitsSet() and AreAllBitsSet() ([#823](https://github.com/philips-software/amp-embedded-infra-lib/issues/823)) ([f83c37b](https://github.com/philips-software/amp-embedded-infra-lib/commit/f83c37bb48f733b7e7969d52a0432b98db798113))
* Add ble dtm interface ([#844](https://github.com/philips-software/amp-embedded-infra-lib/issues/844)) ([394cf55](https://github.com/philips-software/amp-embedded-infra-lib/commit/394cf55e9fdc3c1bf104b589ba4824100975dbab))
* Add ble dtm protobuf ([#852](https://github.com/philips-software/amp-embedded-infra-lib/issues/852)) ([587b60a](https://github.com/philips-software/amp-embedded-infra-lib/commit/587b60aafff839b3c7a98165e4cba8e54449cd62))
* Add EchoOnSesameDiffieHellman ([#835](https://github.com/philips-software/amp-embedded-infra-lib/issues/835)) ([384a6a9](https://github.com/philips-software/amp-embedded-infra-lib/commit/384a6a94fc967f432070dbf7b784197acce78fab))
* Add error code to GattClient operations ([#843](https://github.com/philips-software/amp-embedded-infra-lib/issues/843)) ([4b5b4eb](https://github.com/philips-software/amp-embedded-infra-lib/commit/4b5b4eb3adafb1aea164b84b19a7b8b1367fc94e))
* Add NoneAllocated to SharedObjectAllocator ([#808](https://github.com/philips-software/amp-embedded-infra-lib/issues/808)) ([ed9ac24](https://github.com/philips-software/amp-embedded-infra-lib/commit/ed9ac24de4934f103975b71da277d13c28674746))
* Add PulseWidthModulation hal interface ([#834](https://github.com/philips-software/amp-embedded-infra-lib/issues/834)) ([a216de3](https://github.com/philips-software/amp-embedded-infra-lib/commit/a216de39bb3eab10c736a1f62ee734e79658af1d))
* Add sector config for external spi flash ([#848](https://github.com/philips-software/amp-embedded-infra-lib/issues/848)) ([0c71dd6](https://github.com/philips-software/amp-embedded-infra-lib/commit/0c71dd6956464953b9230a5313faf982d77c6f9e))
* Add support to create x509 certificates ([#826](https://github.com/philips-software/amp-embedded-infra-lib/issues/826)) ([7dfa477](https://github.com/philips-software/amp-embedded-infra-lib/commit/7dfa477e696294e13d40253f9e0935cd36f4e06f))
* Add support to resolve MAC address ([#792](https://github.com/philips-software/amp-embedded-infra-lib/issues/792)) ([3b8d1a4](https://github.com/philips-software/amp-embedded-infra-lib/commit/3b8d1a4703a6533d2dbc93322a044839b40da2d1))
* Added configuration to enable tls 1.3  ([#820](https://github.com/philips-software/amp-embedded-infra-lib/issues/820)) ([c392d44](https://github.com/philips-software/amp-embedded-infra-lib/commit/c392d44dcd24318a15f3465e6583a002704f8d63))
* Added GetIntegerAs to JsonObject to convert a JsonValue to a target integer width with bounds checking ([#830](https://github.com/philips-software/amp-embedded-infra-lib/issues/830)) ([c4c26e0](https://github.com/philips-software/amp-embedded-infra-lib/commit/c4c26e05d5b559757824c72830269279dc0e3796))
* Allow stopping AdcMultiChannel measurements ([#859](https://github.com/philips-software/amp-embedded-infra-lib/issues/859)) ([c01515a](https://github.com/philips-software/amp-embedded-infra-lib/commit/c01515ad8f2e05d15c71f8887e8d6c03daea0e2b))
* Documentation update ([#809](https://github.com/philips-software/amp-embedded-infra-lib/issues/809)) ([661a1ee](https://github.com/philips-software/amp-embedded-infra-lib/commit/661a1eeee5cc787f8ab4565c4e7e561bbdaef2a6))
* Streamed http put and post without chunked transfer encoding ([#817](https://github.com/philips-software/amp-embedded-infra-lib/issues/817)) ([1943573](https://github.com/philips-software/amp-embedded-infra-lib/commit/1943573ebc842bba73d8d78cecda11d5dd26e130))
* Update mbedtls from v3.2.1 to v3.6.2 ([#813](https://github.com/philips-software/amp-embedded-infra-lib/issues/813)) ([46b4fe8](https://github.com/philips-software/amp-embedded-infra-lib/commit/46b4fe8c0bc95227959cc5adf0a5f4678c791b98))
* Updated Gap to allow connection param setting and interval change for ble internal flash ([#850](https://github.com/philips-software/amp-embedded-infra-lib/issues/850)) ([72cf794](https://github.com/philips-software/amp-embedded-infra-lib/commit/72cf794a4a253473f39fde91b021f6b394d1bfd5))
* Updated mbedtls config file to latest ([#837](https://github.com/philips-software/amp-embedded-infra-lib/issues/837)) ([dc73dfa](https://github.com/philips-software/amp-embedded-infra-lib/commit/dc73dfaa908a649966cc4c344583c37fbb681042))


### Bug Fixes

* Keep EchoOnConnection alive while the factory is alive ([#840](https://github.com/philips-software/amp-embedded-infra-lib/issues/840)) ([3cdb0c4](https://github.com/philips-software/amp-embedded-infra-lib/commit/3cdb0c458915d17a13c97ce558b875ed1b3eeb9c))
* Keep websocket alive while reader or writer is alive ([#839](https://github.com/philips-software/amp-embedded-infra-lib/issues/839)) ([99efc71](https://github.com/philips-software/amp-embedded-infra-lib/commit/99efc7156a78e39bb18eca263a25d129e0664185))
* Keep websocket alive while reader or writer is alive ([#849](https://github.com/philips-software/amp-embedded-infra-lib/issues/849)) ([ff2743b](https://github.com/philips-software/amp-embedded-infra-lib/commit/ff2743bb3789c48754be58a60db3115fe56b46e4))
* Revert "fix: keep websocket alive while reader or writer is alive ([#839](https://github.com/philips-software/amp-embedded-infra-lib/issues/839))" ([#847](https://github.com/philips-software/amp-embedded-infra-lib/issues/847)) ([eb0fa86](https://github.com/philips-software/amp-embedded-infra-lib/commit/eb0fa86e424b3c2c2735965ca576f681cb920422))
* Services/util/SesameSecured: avoid timing attack on verifying MAC ([#818](https://github.com/philips-software/amp-embedded-infra-lib/issues/818)) ([51dca2d](https://github.com/philips-software/amp-embedded-infra-lib/commit/51dca2dd532975e17cc53e5f43521916ebb2657e))
* Solved crash using uart linux when starting the read thread ([#832](https://github.com/philips-software/amp-embedded-infra-lib/issues/832)) ([a23f00f](https://github.com/philips-software/amp-embedded-infra-lib/commit/a23f00f0ab278d6c6dd7872f5987372f288d5cb0))

## [7.1.0](https://github.com/philips-software/amp-embedded-infra-lib/compare/v7.0.0...v7.1.0) (2025-01-15)


### Features

* Add AdcMultiChannel interface ([#784](https://github.com/philips-software/amp-embedded-infra-lib/issues/784)) ([c77731b](https://github.com/philips-software/amp-embedded-infra-lib/commit/c77731ba79bfbe8af22450cf33fcdf4fd30a3587))
* Add ble state 'initiating' ([bcfe895](https://github.com/philips-software/amp-embedded-infra-lib/commit/bcfe895ad4509290a47759763412e638f600a0a6))
* Add instantiations for EchoOnSesameSecured ([#801](https://github.com/philips-software/amp-embedded-infra-lib/issues/801)) ([4c5d083](https://github.com/philips-software/amp-embedded-infra-lib/commit/4c5d083fe29af7a31d9a914e83be7aa5675d8930))
* Add query and fragment parsing to HttpRequestParser ([#766](https://github.com/philips-software/amp-embedded-infra-lib/issues/766)) ([644934b](https://github.com/philips-software/amp-embedded-infra-lib/commit/644934b74cbf7818b76443b4dc6b1cf53a574dc0))
* Add TimerLimitedRepeating::Start overload to support TriggerImmediately ([#760](https://github.com/philips-software/amp-embedded-infra-lib/issues/760)) ([631ec6c](https://github.com/philips-software/amp-embedded-infra-lib/commit/631ec6c217c15b850f4007e55457c71939571b93))
* Add verb and target to HttpClientAuthentication to enable Digest authentication ([#768](https://github.com/philips-software/amp-embedded-infra-lib/issues/768)) ([ea7de38](https://github.com/philips-software/amp-embedded-infra-lib/commit/ea7de38a0830e585dd481779b308b3812179d49a))
* Added starts_with ends_with and ""_s literal for Bounded(Const)String ([#777](https://github.com/philips-software/amp-embedded-infra-lib/issues/777)) ([6c5cb00](https://github.com/philips-software/amp-embedded-infra-lib/commit/6c5cb009407dbc58b7d3727e65930cfd3c40f76c))
* Changed `BoundedString::copy` to copy up to `length-pos` characters ([#779](https://github.com/philips-software/amp-embedded-infra-lib/issues/779)) ([6659905](https://github.com/philips-software/amp-embedded-infra-lib/commit/665990562db32570e9386168fbb9cea48f5e86dd))
* Extend GattClient interface with enable/disable indication/notification ([#744](https://github.com/philips-software/amp-embedded-infra-lib/issues/744)) ([e110c4d](https://github.com/philips-software/amp-embedded-infra-lib/commit/e110c4d31115e2ae14e91bbc40f9cf0f4fa3cb7c))
* Improve hal::Can::Id ([#786](https://github.com/philips-software/amp-embedded-infra-lib/issues/786)) ([50860b1](https://github.com/philips-software/amp-embedded-infra-lib/commit/50860b19f357ababa90d056d3d7cd67f6b7e0ac7))
* infra::Optional returns the type on Emplace instead of void ([#762](https://github.com/philips-software/amp-embedded-infra-lib/issues/762)) ([49bce7d](https://github.com/philips-software/amp-embedded-infra-lib/commit/49bce7d56bdd656a8c50f5835dab2ae509838c67))
* Make all hal::Can::Id functions constexpr and add static assert tests ([#803](https://github.com/philips-software/amp-embedded-infra-lib/issues/803)) ([6184a66](https://github.com/philips-software/amp-embedded-infra-lib/commit/6184a66a231354c7e5b1b3ef2fa8fd6e479d5a68))
* Make terminal's hardcoded sizes configurable ([#798](https://github.com/philips-software/amp-embedded-infra-lib/issues/798)) ([9cc6606](https://github.com/philips-software/amp-embedded-infra-lib/commit/9cc66069a0ed7c9f2ed582234658459040bf5bec))
* Refactor BodyReader handling in HttpClient implementations ([#781](https://github.com/philips-software/amp-embedded-infra-lib/issues/781)) ([6c84af5](https://github.com/philips-software/amp-embedded-infra-lib/commit/6c84af5324c79219059d1066cc5ce3aad8f2b927))
* Replaced assert with really_assert to align `BoundedString` overflow behaviour with other `Bounded` classes ([#780](https://github.com/philips-software/amp-embedded-infra-lib/issues/780)) ([d3b1218](https://github.com/philips-software/amp-embedded-infra-lib/commit/d3b12180e6ff6082911d857f68454c505458c10a))


### Bug Fixes

* Assert when serial server and terminal receive data queue is full ([#802](https://github.com/philips-software/amp-embedded-infra-lib/issues/802)) ([8a83678](https://github.com/philips-software/amp-embedded-infra-lib/commit/8a83678d41cc1dcf956e328ac893865688765021))
* In HttpClientApplication don't crash when detaching during StatusAvailable ([#770](https://github.com/philips-software/amp-embedded-infra-lib/issues/770)) ([e626133](https://github.com/philips-software/amp-embedded-infra-lib/commit/e626133f463b6df2630be14d50df2a4b9c232bf2))
* When opening an ECHO connection over websockets, use the full URL ([#799](https://github.com/philips-software/amp-embedded-infra-lib/issues/799)) ([4f62987](https://github.com/philips-software/amp-embedded-infra-lib/commit/4f62987aaa129baf88bbd39f2137120fec5f0e89))
* Workaround lwip dhcp+auto-ip issue ([#753](https://github.com/philips-software/amp-embedded-infra-lib/issues/753)) ([2bb0caf](https://github.com/philips-software/amp-embedded-infra-lib/commit/2bb0cafbfec225fcf9fff8d564de65d75bbda55a))

## [7.0.0](https://github.com/philips-software/amp-embedded-infra-lib/compare/v6.1.0...v7.0.0) (2024-10-24)


### ⚠ BREAKING CHANGES

* sesame stack which does not execute in interrupt context ([#514](https://github.com/philips-software/amp-embedded-infra-lib/issues/514))

### Features

* Add 256bit ecdsa key support for upgrade pack builder ([#657](https://github.com/philips-software/amp-embedded-infra-lib/issues/657)) ([a72b4d4](https://github.com/philips-software/amp-embedded-infra-lib/commit/a72b4d4a85df0a207675c64a09c630d59a26b20c))
* Add custom clang-format file support ([#668](https://github.com/philips-software/amp-embedded-infra-lib/issues/668)) ([3653875](https://github.com/philips-software/amp-embedded-infra-lib/commit/3653875fa54af2f6c5f610e07177a044821c3b86))
* Add NewConnectionStrategy to SingleConnectionListener ([#747](https://github.com/philips-software/amp-embedded-infra-lib/issues/747)) ([66e4f4a](https://github.com/philips-software/amp-embedded-infra-lib/commit/66e4f4ad7b6b5171c710bea647223db5f7b85f08))
* Add NotifyingSharedOptional::OnAllocatable overload ([#667](https://github.com/philips-software/amp-embedded-infra-lib/issues/667)) ([cb37f67](https://github.com/philips-software/amp-embedded-infra-lib/commit/cb37f67e787ef608dfe7f60aa5df67b05aa71508))
* Add osal/threadx/EventDispatcherThreadX ([#637](https://github.com/philips-software/amp-embedded-infra-lib/issues/637)) ([8c66ddd](https://github.com/philips-software/amp-embedded-infra-lib/commit/8c66dddb6d6efa5d25d097f5c7ffbc74b8362dc9))
* Add selection of TCP echo port to echo_console ([#748](https://github.com/philips-software/amp-embedded-infra-lib/issues/748)) ([3d2622f](https://github.com/philips-software/amp-embedded-infra-lib/commit/3d2622f3674a7d390fdda98fe33852e22cb21f7d))
* Added EcDsa256 bit support for sign and verify ([#651](https://github.com/philips-software/amp-embedded-infra-lib/issues/651)) ([bc39360](https://github.com/philips-software/amp-embedded-infra-lib/commit/bc39360c56bf232e5ac8a951323e2bacd9f34189))
* Added infra::MockFunction helper function for testing callbacks via infra::Function ([#658](https://github.com/philips-software/amp-embedded-infra-lib/issues/658)) ([49810ee](https://github.com/philips-software/amp-embedded-infra-lib/commit/49810eef4d70e477dc8d96b947263d621fe47bda))
* Crc with automatic table generation ([#636](https://github.com/philips-software/amp-embedded-infra-lib/issues/636)) ([23ac162](https://github.com/philips-software/amp-embedded-infra-lib/commit/23ac162fbd3be451bd0b6a3d4488e6c8b9d38b1b))
* Enable SHA384 and SHA512 on mbedtls ([#745](https://github.com/philips-software/amp-embedded-infra-lib/issues/745)) ([2c0351e](https://github.com/philips-software/amp-embedded-infra-lib/commit/2c0351e4c5ce4f212ed1179ee53d52f555c1a13d))
* Extend gpio interrupt interface to enable immediate interrupt handlers ([#721](https://github.com/philips-software/amp-embedded-infra-lib/issues/721)) ([95ddf85](https://github.com/philips-software/amp-embedded-infra-lib/commit/95ddf856192b8eb7e7282f3cb6f4e028aef200ad))
* Gap proto extension before sesame ([#688](https://github.com/philips-software/amp-embedded-infra-lib/issues/688)) ([d5efa72](https://github.com/philips-software/amp-embedded-infra-lib/commit/d5efa729fd51f7c734e6ee751eb255f4acfc8246))
* Generate string literals ([#699](https://github.com/philips-software/amp-embedded-infra-lib/issues/699)) ([d272b1f](https://github.com/philips-software/amp-embedded-infra-lib/commit/d272b1f8774435755ecb8e0e51f8a1873612b692))
* HttpClientBasic will now reset the contentError flag before a new connection is attempted ([#598](https://github.com/philips-software/amp-embedded-infra-lib/issues/598)) ([c0e6755](https://github.com/philips-software/amp-embedded-infra-lib/commit/c0e67552bc328b1947f44ed0370cea6820c0512d))
* Implement persisted mbed tls session ([#602](https://github.com/philips-software/amp-embedded-infra-lib/issues/602)) ([53d45ce](https://github.com/philips-software/amp-embedded-infra-lib/commit/53d45ce8006c6a6e504ee90266feaa8b3ad235bc))
* Make I2cAddress constexpr ([#740](https://github.com/philips-software/amp-embedded-infra-lib/issues/740)) ([ca31705](https://github.com/philips-software/amp-embedded-infra-lib/commit/ca31705a21937ceb07a654d8828eb8f982f468e1))
* Protobuf: add support for optional keyword ([#661](https://github.com/philips-software/amp-embedded-infra-lib/issues/661)) ([82032aa](https://github.com/philips-software/amp-embedded-infra-lib/commit/82032aaeceed20d8b5fd588456e9b600da7a8263))
* Protobuf: add support for optional keyword ([#665](https://github.com/philips-software/amp-embedded-infra-lib/issues/665)) ([b33ed06](https://github.com/philips-software/amp-embedded-infra-lib/commit/b33ed0647d149cb6af81bcbe9daeeb6c4c6e92ab))
* Sesame stack which does not execute in interrupt context ([#514](https://github.com/philips-software/amp-embedded-infra-lib/issues/514)) ([4dc5736](https://github.com/philips-software/amp-embedded-infra-lib/commit/4dc5736b2814734a66a1de75d2eabb356d1ed6ff))


### Bug Fixes

* Echo: only ContinueReceiveMessage() when readerPtr != nullptr ([#701](https://github.com/philips-software/amp-embedded-infra-lib/issues/701)) ([81c87c4](https://github.com/philips-software/amp-embedded-infra-lib/commit/81c87c4926cbdb89830c4003277a1919a26a6cec))
* **echo:** Fix generation of tracer class for empty services ([#671](https://github.com/philips-software/amp-embedded-infra-lib/issues/671)) ([751fefd](https://github.com/philips-software/amp-embedded-infra-lib/commit/751fefdd673e364c492efcaa2bf892281f73c396))
* **echo:** Support serializing nested messages ([#670](https://github.com/philips-software/amp-embedded-infra-lib/issues/670)) ([63c55e0](https://github.com/philips-software/amp-embedded-infra-lib/commit/63c55e048888397a3b163762e919256e4fe1f2da))
* Fix move construct and move assign for Variant ([#749](https://github.com/philips-software/amp-embedded-infra-lib/issues/749)) ([ed39658](https://github.com/philips-software/amp-embedded-infra-lib/commit/ed3965834d98c8bb30fefeb594997bf9b5fec4cc))
* Pad 0xff when add hex and elf to upgrade pack ([#646](https://github.com/philips-software/amp-embedded-infra-lib/issues/646)) ([5c5d318](https://github.com/philips-software/amp-embedded-infra-lib/commit/5c5d3186c45e3463d57535a1d07cf011da91f6dc))
* Services.echo_console: parsing tokens of nested messages and arrays, formatting of messages, and properly close upon losing connection ([#712](https://github.com/philips-software/amp-embedded-infra-lib/issues/712)) ([4a69845](https://github.com/philips-software/amp-embedded-infra-lib/commit/4a69845e0b2ffa44a96b80a792db5a9b44e98742))
* Tcp packet fragmentation ([#700](https://github.com/philips-software/amp-embedded-infra-lib/issues/700)) ([c419e54](https://github.com/philips-software/amp-embedded-infra-lib/commit/c419e5473bdb46fa90bd7282614435f5ab511a10))
* Timer limited repeat ([#659](https://github.com/philips-software/amp-embedded-infra-lib/issues/659)) ([4f2a49e](https://github.com/philips-software/amp-embedded-infra-lib/commit/4f2a49ee501f358965bdb54737f666cf1bafb407))
* Trace outgoing echo calls ([#710](https://github.com/philips-software/amp-embedded-infra-lib/issues/710)) ([279bb62](https://github.com/philips-software/amp-embedded-infra-lib/commit/279bb6295d1d1c0d7fa9849e6a7ca04805ab84b0))
* UartUnix receiveData callback being called after destruction ([#677](https://github.com/philips-software/amp-embedded-infra-lib/issues/677)) ([65f164b](https://github.com/philips-software/amp-embedded-infra-lib/commit/65f164b480720379607497f61ad276f35d0474c2))

## [6.1.0](https://github.com/philips-software/amp-embedded-infra-lib/compare/v6.0.0...v6.1.0) (2024-05-01)


### Features

* Add connection factory with name resolver mbed tls ([#536](https://github.com/philips-software/amp-embedded-infra-lib/issues/536)) ([af200d2](https://github.com/philips-software/amp-embedded-infra-lib/commit/af200d2262340ed065ed36dade63ea9639210231))
* Add FlashHeterogenous ([#549](https://github.com/philips-software/amp-embedded-infra-lib/issues/549)) ([a0deadb](https://github.com/philips-software/amp-embedded-infra-lib/commit/a0deadb8bd6800b1cda2a1c28f3f4d2713b37c04))
* Add Segger RTT tracing output option ([#572](https://github.com/philips-software/amp-embedded-infra-lib/issues/572)) ([16529d7](https://github.com/philips-software/amp-embedded-infra-lib/commit/16529d773417547c2c08163eedf6fb8ff7035227))
* Changed compile definitions to be compatible with the gnu assembler ([#554](https://github.com/philips-software/amp-embedded-infra-lib/issues/554)) ([5a5e5dc](https://github.com/philips-software/amp-embedded-infra-lib/commit/5a5e5dca2cc522875b13f8a8ceebc73037dc0c94))
* Disabled documentation warning when compiling with AppleClang ([#618](https://github.com/philips-software/amp-embedded-infra-lib/issues/618)) ([5fd230a](https://github.com/philips-software/amp-embedded-infra-lib/commit/5fd230aa0c71787108fa7320dddc3478eee8b2ac))
* Services/network/HttpClientBasic is now able to process more than 1 request ([#576](https://github.com/philips-software/amp-embedded-infra-lib/issues/576)) ([0df2625](https://github.com/philips-software/amp-embedded-infra-lib/commit/0df26250e0e0894e7a3bb9af2d0306aa4d6cc312))


### Bug Fixes

* Avoid overflow when scheduling TimerSingleShot ([#612](https://github.com/philips-software/amp-embedded-infra-lib/issues/612)) ([ea4683c](https://github.com/philips-software/amp-embedded-infra-lib/commit/ea4683c464a2272936995bc89a9ff9bed506d1a7))
* Ble advertisement parser erroneous data handling ([#600](https://github.com/philips-software/amp-embedded-infra-lib/issues/600)) ([f6d6b5e](https://github.com/philips-software/amp-embedded-infra-lib/commit/f6d6b5efb7ee6bad5d13079310d40280803586c7))
* BufferingStreamReader OOB access and Echo segments calculated correctly ([#569](https://github.com/philips-software/amp-embedded-infra-lib/issues/569)) ([b1c1d12](https://github.com/philips-software/amp-embedded-infra-lib/commit/b1c1d12d8bb3414cfd52b6b295388c472c1f7f12))
* ConnectionMbedTls no longer calls DataReceived() with 0 bytes ([#585](https://github.com/philips-software/amp-embedded-infra-lib/issues/585)) ([cd74d66](https://github.com/philips-software/amp-embedded-infra-lib/commit/cd74d664717066664cbb99cc7619a7919dffbcac))
* Duplicate header guard HAL_UART_HOST_HPP ([#558](https://github.com/philips-software/amp-embedded-infra-lib/issues/558)) ([a8b1e63](https://github.com/philips-software/amp-embedded-infra-lib/commit/a8b1e639d42718fab274590a38f548ffe02270c0))
* Heap memory leak on SerializerFactory::OnHeap ([#561](https://github.com/philips-software/amp-embedded-infra-lib/issues/561)) ([0ed606b](https://github.com/philips-software/amp-embedded-infra-lib/commit/0ed606bb6fdb925e1511314d4f3b25ab19632a18))
* Networking on linux ([#594](https://github.com/philips-software/amp-embedded-infra-lib/issues/594)) ([972ff81](https://github.com/philips-software/amp-embedded-infra-lib/commit/972ff816320440f3ee837d14c50b8c8aa6a516d6))
* Repeated proto message incorrect maxMessageSize calculation ([#617](https://github.com/philips-software/amp-embedded-infra-lib/issues/617)) ([2d28a51](https://github.com/philips-software/amp-embedded-infra-lib/commit/2d28a51a94ab9f41bd776f16db47ed3ad8335e2c))
* Services/network/ConnectionMbedTls: Hostname() may not be invoked after ConnectionEstablished() ([#609](https://github.com/philips-software/amp-embedded-infra-lib/issues/609)) ([fcc469a](https://github.com/philips-software/amp-embedded-infra-lib/commit/fcc469aa899cac1fd712016cf8a0c05a89e27637))
* Services/network/WebSocketClientConnectionObserver: Don't close websocket connection after 1 minute ([#578](https://github.com/philips-software/amp-embedded-infra-lib/issues/578)) ([d2e0c05](https://github.com/philips-software/amp-embedded-infra-lib/commit/d2e0c05d916aeeb88551e42306161ce372bf1aa1))
* Timer jumped shall trigger next trigger time update ([9bbfb53](https://github.com/philips-software/amp-embedded-infra-lib/commit/9bbfb535061a56e76cf9e1aa037269030efff144))
* Timer jumped will trigger next trigger time update ([#590](https://github.com/philips-software/amp-embedded-infra-lib/issues/590)) ([9bbfb53](https://github.com/philips-software/amp-embedded-infra-lib/commit/9bbfb535061a56e76cf9e1aa037269030efff144))

## [6.0.0](https://github.com/philips-software/amp-embedded-infra-lib/compare/v5.0.1...v6.0.0) (2024-01-24)


### ⚠ BREAKING CHANGES

* refactor adc to support multiple samples ([#530](https://github.com/philips-software/amp-embedded-infra-lib/issues/530))

### Features

* Add ExecuteUntil to event dispatchers, add EventDispatcherThreadAware ([#526](https://github.com/philips-software/amp-embedded-infra-lib/issues/526)) ([d05d1f3](https://github.com/philips-software/amp-embedded-infra-lib/commit/d05d1f3fb8272ebe48407cfa42cfe9c938683106))
* Add targets in order upgrade pack ([#488](https://github.com/philips-software/amp-embedded-infra-lib/issues/488)) ([e528794](https://github.com/philips-software/amp-embedded-infra-lib/commit/e528794ef639b5884ade70aa79f6048c3a8ccf58))
* Added generic gatt dis characteristic uuid ([#457](https://github.com/philips-software/amp-embedded-infra-lib/issues/457)) ([be6fdde](https://github.com/philips-software/amp-embedded-infra-lib/commit/be6fddea702f47ef816fe4fc976cdd609c1fbe87))
* Added hal/generic/UartGeneric and hal/generic/SynchronousUartGeneric ([#535](https://github.com/philips-software/amp-embedded-infra-lib/issues/535)) ([799e0ee](https://github.com/philips-software/amp-embedded-infra-lib/commit/799e0eeae498521471a48724fee54564ecb295d5))
* Changed EMIL_ENABLE_GLOBAL_TRACING define to EMIL_ENABLE_TRACING and EMIL_DISABLE_TRACING ([#521](https://github.com/philips-software/amp-embedded-infra-lib/issues/521)) ([2d4eb48](https://github.com/philips-software/amp-embedded-infra-lib/commit/2d4eb489817fc36b35ff758bf4d9acbc3e7ceda5))
* Forward tags to scenario request handler ([#483](https://github.com/philips-software/amp-embedded-infra-lib/issues/483)) ([a66f711](https://github.com/philips-software/amp-embedded-infra-lib/commit/a66f711cd582fa099fe92db0d4995d2f052aba19))
* Made EventDispatcher and EventDispatcherWithWeakptr exception safe when executing an action ([#525](https://github.com/philips-software/amp-embedded-infra-lib/issues/525)) ([46a118c](https://github.com/philips-software/amp-embedded-infra-lib/commit/46a118c9d792981f282abcf8bb980bc754aa152b))
* Optional tracing ([#489](https://github.com/philips-software/amp-embedded-infra-lib/issues/489)) ([0c594d9](https://github.com/philips-software/amp-embedded-infra-lib/commit/0c594d954fa1e5d9458d0dbbbd8f186da735793a))
* Refactor adc to support multiple samples ([#530](https://github.com/philips-software/amp-embedded-infra-lib/issues/530)) ([419f636](https://github.com/philips-software/amp-embedded-infra-lib/commit/419f636bd76f2c0ee2f7524ca548e724bf479e27))


### Bug Fixes

* Handle echo message split over multiple streams ([#481](https://github.com/philips-software/amp-embedded-infra-lib/issues/481)) ([37d7878](https://github.com/philips-software/amp-embedded-infra-lib/commit/37d7878f709090e9d556e9b84c7bf6eeafa1c6e0))
* HttpClientBasic reporting error for reestablished connections ([#473](https://github.com/philips-software/amp-embedded-infra-lib/issues/473)) ([0619299](https://github.com/philips-software/amp-embedded-infra-lib/commit/0619299fb6330cd7cee92ac952fad229317f64f3))
* Incorrect handling of float numbers in json ([#478](https://github.com/philips-software/amp-embedded-infra-lib/issues/478)) ([c8ee456](https://github.com/philips-software/amp-embedded-infra-lib/commit/c8ee456e6936a76a1e7cc3ab18198b7def9d2834))
* Infra/util/Endian: fix comparison against C++ version ([#486](https://github.com/philips-software/amp-embedded-infra-lib/issues/486)) ([4fe74e5](https://github.com/philips-software/amp-embedded-infra-lib/commit/4fe74e5751c90eca2786d263cbf6bca1520a4aba))
* Null json value ([#470](https://github.com/philips-software/amp-embedded-infra-lib/issues/470)) ([e72d48f](https://github.com/philips-software/amp-embedded-infra-lib/commit/e72d48fd105cd8b9fd2cfe5d780a91e4591f89bd))
* Remove \r from end of line of certificates ([#510](https://github.com/philips-software/amp-embedded-infra-lib/issues/510)) ([7f581d8](https://github.com/philips-software/amp-embedded-infra-lib/commit/7f581d87f7eab9d0b4635c25886d9b100cac22a3))
* Remove virtual destructors reducing binary size ([#502](https://github.com/philips-software/amp-embedded-infra-lib/issues/502)) ([fc69a3c](https://github.com/philips-software/amp-embedded-infra-lib/commit/fc69a3c85b2a89018d4c9503378737a967912b31))
* ServiceForwarder with LimitedStreamReader ends up in infinite loop ([#524](https://github.com/philips-software/amp-embedded-infra-lib/issues/524)) ([9e7f949](https://github.com/philips-software/amp-embedded-infra-lib/commit/9e7f949e96493a2dd4240995b535b3c23d455e51))

## [5.0.1](https://github.com/philips-software/amp-embedded-infra-lib/compare/v5.0.0...v5.0.1) (2023-11-15)


### Bug Fixes

* Corrected incorrect destructor syntax ([#460](https://github.com/philips-software/amp-embedded-infra-lib/issues/460)) ([e01dd98](https://github.com/philips-software/amp-embedded-infra-lib/commit/e01dd985d0d4699dc859d3e8fc375c72dccf8a89))
* Various fixes for echo  ([#462](https://github.com/philips-software/amp-embedded-infra-lib/issues/462)) ([0062598](https://github.com/philips-software/amp-embedded-infra-lib/commit/006259893b8bd57b7c0796977cd96fc4bfbcc626))

## [5.0.0](https://github.com/philips-software/amp-embedded-infra-lib/compare/v4.0.0...v5.0.0) (2023-11-09)


### ⚠ BREAKING CHANGES

* generic pairing/bonding classes updated ([#330](https://github.com/philips-software/amp-embedded-infra-lib/issues/330))
* ble interface improvements ([#300](https://github.com/philips-software/amp-embedded-infra-lib/issues/300))

### Features

* Add protobuf/echo/ProtoMessageBuilder ([#416](https://github.com/philips-software/amp-embedded-infra-lib/issues/416)) ([f5260dd](https://github.com/philips-software/amp-embedded-infra-lib/commit/f5260dd65ae4adfea14755dfef04a18074441951))
* Add ServiceProxyResponseQueue ([#338](https://github.com/philips-software/amp-embedded-infra-lib/issues/338)) ([88cb197](https://github.com/philips-software/amp-embedded-infra-lib/commit/88cb197acb2f38d3b6fad00f88983cf15d49c864))
* Add streaming of little endian mac addresses ([#336](https://github.com/philips-software/amp-embedded-infra-lib/issues/336)) ([e3d7fd8](https://github.com/philips-software/amp-embedded-infra-lib/commit/e3d7fd8f12ad934b98a86a6b27d8f574049f12b3))
* Added SerialCommunicationLoopback ([#440](https://github.com/philips-software/amp-embedded-infra-lib/issues/440)) ([2c87dfb](https://github.com/philips-software/amp-embedded-infra-lib/commit/2c87dfb5ecd1e76669af69a97f80c29bfab773b9))
* Ble interface improvements ([#300](https://github.com/philips-software/amp-embedded-infra-lib/issues/300)) ([88a4689](https://github.com/philips-software/amp-embedded-infra-lib/commit/88a4689e8f08e2afe856170aa5b5036f69d1610c))
* Generic pairing/bonding classes updated ([#330](https://github.com/philips-software/amp-embedded-infra-lib/issues/330)) ([dbda405](https://github.com/philips-software/amp-embedded-infra-lib/commit/dbda405cc2ef2d356fbe707df5389042a49c7959))
* Removed Dac.hpp ([#439](https://github.com/philips-software/amp-embedded-infra-lib/issues/439)) ([4b52156](https://github.com/philips-software/amp-embedded-infra-lib/commit/4b5215609b9ee2a6ca72d8d660b8c797aa3e31c9))
* Support payloads bigger than the MaxSendStreamSize ([#331](https://github.com/philips-software/amp-embedded-infra-lib/issues/331)) ([c411f66](https://github.com/philips-software/amp-embedded-infra-lib/commit/c411f66f7ae972786a7fa1134989ab8e4f0631aa))
* Support streaming echo messages ([#435](https://github.com/philips-software/amp-embedded-infra-lib/issues/435)) ([07756bb](https://github.com/philips-software/amp-embedded-infra-lib/commit/07756bb41f068adbf3a2eb76adb2778fff5491f0))


### Bug Fixes

* Add acd sources to lwip ([#400](https://github.com/philips-software/amp-embedded-infra-lib/issues/400)) ([a4f68ef](https://github.com/philips-software/amp-embedded-infra-lib/commit/a4f68efdf19e7b556cb6fe2cba0165908f56be8c))
* Added workaround mbedtls and clang-cl incomatibility ([#441](https://github.com/philips-software/amp-embedded-infra-lib/issues/441)) ([063b595](https://github.com/philips-software/amp-embedded-infra-lib/commit/063b59508f1d09c2675b338c7b54d64934f7792c))
* Cpp:S6232 well-defined type-punning method should be used instead of a union-based one ([d809c17](https://github.com/philips-software/amp-embedded-infra-lib/commit/d809c173cacefd3bf2d661718111d5d301a95fc1))
* Destruction of HttpClientJson while resetting the reader resulted in memory corruption ([#404](https://github.com/philips-software/amp-embedded-infra-lib/issues/404)) ([ed8a8a0](https://github.com/philips-software/amp-embedded-infra-lib/commit/ed8a8a0e5893074fc56fde94cfdb003a870e930c))
* Detaching HttpClient while in HeaderAvailable resulted in a crash ([#406](https://github.com/philips-software/amp-embedded-infra-lib/issues/406)) ([a905a30](https://github.com/philips-software/amp-embedded-infra-lib/commit/a905a306be194c7cf6380e70cf83b668c8d27425))
* Enable service scoping of method invocations in services.echo_console ([#325](https://github.com/philips-software/amp-embedded-infra-lib/issues/325)) ([7090a40](https://github.com/philips-software/amp-embedded-infra-lib/commit/7090a407f50d89073c468381e5207f1c0f56b6c1))
* UpgradePackBuilderFacade setting mbedtls global memory pool on stack ([#324](https://github.com/philips-software/amp-embedded-infra-lib/issues/324)) ([ec567d5](https://github.com/philips-software/amp-embedded-infra-lib/commit/ec567d511f40eb3c0962ac4b6ac3479f64c0a871))
* UpgradePackBuilderFacade setting mbedtls global memory pool on stack, causing a crash when combined with ConnectionMbedTls ([ec567d5](https://github.com/philips-software/amp-embedded-infra-lib/commit/ec567d511f40eb3c0962ac4b6ac3479f64c0a871))

## [4.0.0](https://github.com/philips-software/amp-embedded-infra-lib/compare/v3.2.0...v4.0.0) (2023-06-02)


### ⚠ BREAKING CHANGES

* security for MessageCommunication ([#294](https://github.com/philips-software/amp-embedded-infra-lib/issues/294))

### Features

* Add documentation ([#223](https://github.com/philips-software/amp-embedded-infra-lib/issues/223)) ([d710807](https://github.com/philips-software/amp-embedded-infra-lib/commit/d7108073d4bc139899bbffd0f46de487d5f591ad))
* Merge upstream changes ([#279](https://github.com/philips-software/amp-embedded-infra-lib/issues/279)) ([9856f23](https://github.com/philips-software/amp-embedded-infra-lib/commit/9856f2304b818f69926db810aabadbd2c1a82659))
* Security for MessageCommunication ([#294](https://github.com/philips-software/amp-embedded-infra-lib/issues/294)) ([f6c3f56](https://github.com/philips-software/amp-embedded-infra-lib/commit/f6c3f56e73a8324f87476908a1ef07f243350093))


### Bug Fixes

* Correct order of destruction in EchoForwarderToSerial. ([#291](https://github.com/philips-software/amp-embedded-infra-lib/issues/291)) ([3267831](https://github.com/philips-software/amp-embedded-infra-lib/commit/32678313eb79ee84165c358cb392e5915323ab64))
* CucumberWireProtocolFormatter; max string value size does not fit into stepMatchArgumentsBuffer. ([#311](https://github.com/philips-software/amp-embedded-infra-lib/issues/311)) ([5504202](https://github.com/philips-software/amp-embedded-infra-lib/commit/55042025bfe5c631a2c247a6e90a23d0f437a2fb))
* Ensure forwarding constructors have constraints ([#290](https://github.com/philips-software/amp-embedded-infra-lib/issues/290)) ([5015938](https://github.com/philips-software/amp-embedded-infra-lib/commit/50159383787e330ea784b684da5f6dfc47b49113))
* GattClient notification ([#284](https://github.com/philips-software/amp-embedded-infra-lib/issues/284)) ([15ff387](https://github.com/philips-software/amp-embedded-infra-lib/commit/15ff3873f9f57169217c6a4337f9fac7d1b1f032))
* Line termination mismatch in hex files ([#307](https://github.com/philips-software/amp-embedded-infra-lib/issues/307)) ([47482c3](https://github.com/philips-software/amp-embedded-infra-lib/commit/47482c3b02e76d13437413cfb802e317439a4300))
* Remove superfluous &gt; from cmake/emil_xsltproc.cmake ([#276](https://github.com/philips-software/amp-embedded-infra-lib/issues/276)) ([be139b2](https://github.com/philips-software/amp-embedded-infra-lib/commit/be139b22aff7dd5998eba2d7c409302598f988fb))
* Usable memory loss in HttpClientBasic::Path ([#304](https://github.com/philips-software/amp-embedded-infra-lib/issues/304)) ([d5d4abf](https://github.com/philips-software/amp-embedded-infra-lib/commit/d5d4abf32050cf92bf7c55c5eb227007d04d88e3))

## [3.2.0](https://github.com/philips-software/amp-embedded-infra-lib/compare/v3.1.0...v3.2.0) (2023-04-21)


### Features

* Add websocket client example ([#235](https://github.com/philips-software/amp-embedded-infra-lib/issues/235)) ([d4aa174](https://github.com/philips-software/amp-embedded-infra-lib/commit/d4aa1740d7ccf2d4468d6afc0c54ed4d256636ce))
* Downgrade mbedtls to 3.2.1 from 3.3.0 ([#237](https://github.com/philips-software/amp-embedded-infra-lib/issues/237)) ([bdec832](https://github.com/philips-software/amp-embedded-infra-lib/commit/bdec83287eac3f7a27a9a559821584980633fcfc))
* Workaround OutputStream optimization issue with Visual Studio 2019 ([#258](https://github.com/philips-software/amp-embedded-infra-lib/issues/258)) ([ea3de1e](https://github.com/philips-software/amp-embedded-infra-lib/commit/ea3de1eeaf99649cdbf558cf11c650795662c2e9))


### Bug Fixes

* Decouple host and embedded builds ([#225](https://github.com/philips-software/amp-embedded-infra-lib/issues/225)) ([d443b16](https://github.com/philips-software/amp-embedded-infra-lib/commit/d443b165b0b2bc821735aa10e6c2fa392299f1fe))
* Protobuf/echo/EchoInstantiation: fix compilation errors ([#267](https://github.com/philips-software/amp-embedded-infra-lib/issues/267)) ([9b53dc1](https://github.com/philips-software/amp-embedded-infra-lib/commit/9b53dc1f77f944ce17d060a7d14fb5087f035677))

## [3.1.0](https://github.com/philips-software/amp-embedded-infra-lib/compare/v3.0.0...v3.1.0) (2023-03-23)


### Features

* **echo_console:** Add support for ECHO over websockets over http ([#230](https://github.com/philips-software/amp-embedded-infra-lib/issues/230)) ([b814f0e](https://github.com/philips-software/amp-embedded-infra-lib/commit/b814f0e6a85f2b5a3a70b01c114d2d9f5ef5d78d))
* **osal:** Add osal ([#82](https://github.com/philips-software/amp-embedded-infra-lib/issues/82)) ([3f5c568](https://github.com/philips-software/amp-embedded-infra-lib/commit/3f5c56868f63ea5d53da39caa63248b6536196b3))


### Bug Fixes

* Osx socket implementation ([#232](https://github.com/philips-software/amp-embedded-infra-lib/issues/232)) ([e127311](https://github.com/philips-software/amp-embedded-infra-lib/commit/e127311db5a33ab7110285794e2e728e3a3d4ed3))

## [3.0.0](https://github.com/philips-software/amp-embedded-infra-lib/compare/v2.2.1...v3.0.0) (2023-03-08)


### ⚠ BREAKING CHANGES

* add upgrade.pack_builder_instantations ([#190](https://github.com/philips-software/amp-embedded-infra-lib/issues/190))

### Features

* Add upgrade.pack_builder_instantations ([#190](https://github.com/philips-software/amp-embedded-infra-lib/issues/190)) ([5b6bf6f](https://github.com/philips-software/amp-embedded-infra-lib/commit/5b6bf6f0ebb6788c9a798a142aee3c15ddb25ee3))
* Compile on gcc windows ([#194](https://github.com/philips-software/amp-embedded-infra-lib/issues/194)) ([ab191f4](https://github.com/philips-software/amp-embedded-infra-lib/commit/ab191f4c830e7f534aeb7fd9991e112fd26d48c5))


### Bug Fixes

* Add check for availability of __has_cpp_attribute ([#218](https://github.com/philips-software/amp-embedded-infra-lib/issues/218)) ([98b5c8d](https://github.com/philips-software/amp-embedded-infra-lib/commit/98b5c8d89e7aab8819a4c2668be8aebe886cf303)), closes [#134](https://github.com/philips-software/amp-embedded-infra-lib/issues/134)
* Add missing overloads to JsonObjectFormatter ([#212](https://github.com/philips-software/amp-embedded-infra-lib/issues/212)) ([c4047c3](https://github.com/philips-software/amp-embedded-infra-lib/commit/c4047c3f974ba6e35bc5368dfee88ba6baf6ea9e))
* **external/protoc:** Download protoc for correct host architecture ([#214](https://github.com/philips-software/amp-embedded-infra-lib/issues/214)) ([6ed6bd1](https://github.com/philips-software/amp-embedded-infra-lib/commit/6ed6bd129cb33ce2627b8f5167eced74bc8656b3))
* **hal/windows:** Correct header sequence for UartPortFinder ([#209](https://github.com/philips-software/amp-embedded-infra-lib/issues/209)) ([d102e2b](https://github.com/philips-software/amp-embedded-infra-lib/commit/d102e2b5a732a9aa53ca17a0244739fc768c45a5))

## [2.2.1](https://github.com/philips-software/amp-embedded-infra-lib/compare/v2.2.0...v2.2.1) (2023-01-25)


### Bug Fixes

* Use gh cli to publish release assets ([#184](https://github.com/philips-software/amp-embedded-infra-lib/issues/184)) ([9de4c45](https://github.com/philips-software/amp-embedded-infra-lib/commit/9de4c453be231feea5f973968ad908355d8c6e43))

## [2.2.0](https://github.com/philips-software/amp-embedded-infra-lib/compare/v2.1.0...v2.2.0) (2023-01-24)


### Features

* Add cmake/emil_folderize.cmake ([#165](https://github.com/philips-software/amp-embedded-infra-lib/issues/165)) ([b3705c9](https://github.com/philips-software/amp-embedded-infra-lib/commit/b3705c947648fa3f492af58cbbd136083f5f3cf0))
* Allow external lwip ([#164](https://github.com/philips-software/amp-embedded-infra-lib/issues/164)) ([05ab97a](https://github.com/philips-software/amp-embedded-infra-lib/commit/05ab97afd339828da10bb6bea225cf5a09327617))
* Apply clang-format to all files ([#171](https://github.com/philips-software/amp-embedded-infra-lib/issues/171)) ([61455f9](https://github.com/philips-software/amp-embedded-infra-lib/commit/61455f92e156ad557d8461aa8fdd86ede55a0726))
* Update mbedtls from 3.2.1 to 3.3.0 ([#183](https://github.com/philips-software/amp-embedded-infra-lib/issues/183)) ([e51d7db](https://github.com/philips-software/amp-embedded-infra-lib/commit/e51d7dbf63226b06959a5927722aa64074a1981b))


### Bug Fixes

* **.vscode/tasks.json:** Call correct clangformat target ([#178](https://github.com/philips-software/amp-embedded-infra-lib/issues/178)) ([a3427b3](https://github.com/philips-software/amp-embedded-infra-lib/commit/a3427b302c24354a267d0b1bec74f79b17ba3d2d))
* **protobuf:** More granular control over excluded warnings ([354e15e](https://github.com/philips-software/amp-embedded-infra-lib/commit/354e15e872674a64f69b8bf6556701cba3b33cfc))
* Release asset upload ([#150](https://github.com/philips-software/amp-embedded-infra-lib/issues/150)) ([76b5fd1](https://github.com/philips-software/amp-embedded-infra-lib/commit/76b5fd1cfd9f552abd14666f3c153c1116661c1d))
* Use EMIL_MAYBE_UNUSED ([3d9834d](https://github.com/philips-software/amp-embedded-infra-lib/commit/3d9834d0e334c9472e83b2468071db144488a744))
* Use EMIL_MAYBE_UNUSED in version file generation ([#177](https://github.com/philips-software/amp-embedded-infra-lib/issues/177)) ([3d9834d](https://github.com/philips-software/amp-embedded-infra-lib/commit/3d9834d0e334c9472e83b2468071db144488a744))

## [2.1.0](https://github.com/philips-software/amp-embedded-infra-lib/compare/v1.3.0...v2.1.0) (2022-12-21)


### Features

* Add clusterfuzzlite action ([#113](https://github.com/philips-software/amp-embedded-infra-lib/issues/113)) ([7be93ab](https://github.com/philips-software/amp-embedded-infra-lib/commit/7be93ab7efb3823d673c068f50cc3780a1aa4db5))
* Add debug support to devcontainer ([ab92693](https://github.com/philips-software/amp-embedded-infra-lib/commit/ab926932f7879c63cc91042e45965bc2e344b00e))
* Add fuzz testing ([#109](https://github.com/philips-software/amp-embedded-infra-lib/issues/109)) ([23061b9](https://github.com/philips-software/amp-embedded-infra-lib/commit/23061b9f0082f5a7851dad1a3c25cbfb32c68f9c))
* Add openssf best practices badge ([#112](https://github.com/philips-software/amp-embedded-infra-lib/issues/112)) ([41528bd](https://github.com/philips-software/amp-embedded-infra-lib/commit/41528bd06b01612ec33793ae49d4f17ed3d92808))
* Add release-please action ([#147](https://github.com/philips-software/amp-embedded-infra-lib/issues/147)) ([45fa1e9](https://github.com/philips-software/amp-embedded-infra-lib/commit/45fa1e9148a7aa2fe758410d48cd195e30e20335))
* Add rpc example ([#141](https://github.com/philips-software/amp-embedded-infra-lib/issues/141)) ([0e0d709](https://github.com/philips-software/amp-embedded-infra-lib/commit/0e0d709b7354c4050ea9bbfba95bf206f8f30450))
* Enable installer package generation ([#138](https://github.com/philips-software/amp-embedded-infra-lib/issues/138)) ([169dd81](https://github.com/philips-software/amp-embedded-infra-lib/commit/169dd81ac8623390b917606bcdae35990789c9d5))
* Export mutation testing result to Sonar ([#105](https://github.com/philips-software/amp-embedded-infra-lib/issues/105)) ([e7f22cd](https://github.com/philips-software/amp-embedded-infra-lib/commit/e7f22cd4e11c44bc981c5af26414d491d5e23f3f))
* Fix fuzzing builds ([#125](https://github.com/philips-software/amp-embedded-infra-lib/issues/125)) ([4e34bc3](https://github.com/philips-software/amp-embedded-infra-lib/commit/4e34bc3e4fcc3a6aedfa10914c912ec9f6555383))
* Fix sonar findings ([#107](https://github.com/philips-software/amp-embedded-infra-lib/issues/107)) ([b2d3935](https://github.com/philips-software/amp-embedded-infra-lib/commit/b2d3935a176c5bc48f09a60ac7237d6926be33b1))
* Fix Sonar findings ([#129](https://github.com/philips-software/amp-embedded-infra-lib/issues/129)) ([455c787](https://github.com/philips-software/amp-embedded-infra-lib/commit/455c787e2ba856d6264967b1af5231a0c6dd18be))
* Generalize examples ([#131](https://github.com/philips-software/amp-embedded-infra-lib/issues/131)) ([dfeb251](https://github.com/philips-software/amp-embedded-infra-lib/commit/dfeb251aba7350a8d6964af9e4b60c2ae175dbfa))
* Hal unix ([#136](https://github.com/philips-software/amp-embedded-infra-lib/issues/136)) ([57817da](https://github.com/philips-software/amp-embedded-infra-lib/commit/57817da690591a9ba31ace66f7e88d6ae2ab73a7))
* Increase Gatt test coverage ([77d297e](https://github.com/philips-software/amp-embedded-infra-lib/commit/77d297e11004b995eb0648a47b7b803da8c36f8c))
* **infra/util/Endian.hpp:** Add constexpr, and endianness detection ([1120b48](https://github.com/philips-software/amp-embedded-infra-lib/commit/1120b4815410bf855163cff7ccc2dc33f3fb2b79))
* Port echo console ([#135](https://github.com/philips-software/amp-embedded-infra-lib/issues/135)) ([c175bae](https://github.com/philips-software/amp-embedded-infra-lib/commit/c175bae6fec44c61039013ff494c6ddfcc740a37))
* Update devcontainer ([7ed3b33](https://github.com/philips-software/amp-embedded-infra-lib/commit/7ed3b33d1d5113004f8172f180b6828d44f8c24f))
* Update mbedtls to v3.2.1 ([4739af3](https://github.com/philips-software/amp-embedded-infra-lib/commit/4739af351fb2a71493608f895aca529bd40c2e98))
* Update protobuf to 3.21.9.0 (v21.9) ([#106](https://github.com/philips-software/amp-embedded-infra-lib/issues/106)) ([76f8e77](https://github.com/philips-software/amp-embedded-infra-lib/commit/76f8e775344923ce984588acd359e1dc33903d3b))


### Bug Fixes

* Convert services/ble/test CMakeLists from ccola to plain CMake ([8c22f65](https://github.com/philips-software/amp-embedded-infra-lib/commit/8c22f65d6d95de109bfa3a9ac12b0a0fffbdc0ec))
* **devcontainer:** Select correct base image version ([#114](https://github.com/philips-software/amp-embedded-infra-lib/issues/114)) ([041d64b](https://github.com/philips-software/amp-embedded-infra-lib/commit/041d64b00f5f35d8ff2c3550fe7b69f31adfe32a))
* Flag false positive of cpp:S836 ([01b2599](https://github.com/philips-software/amp-embedded-infra-lib/commit/01b2599075e8b5a1ee1c943260b62f4c7856deb5))
* Include(CTest) should be called from top-level ([5163094](https://github.com/philips-software/amp-embedded-infra-lib/commit/5163094409620dd6488c89e759e82f2533575035))
* Increase coverage ([587b940](https://github.com/philips-software/amp-embedded-infra-lib/commit/587b940b2722158b780623a17db7c9fc6c4feeb5))
* **protoc:** Propagate link libraries in proto deps ([d609e66](https://github.com/philips-software/amp-embedded-infra-lib/commit/d609e667faedb0c20639107b0bc565aca855c94a))
* Sonar cpp:S128 ([d7b4776](https://github.com/philips-software/amp-embedded-infra-lib/commit/d7b4776bf65140f29ff9d426fc92b1331df0d6c9))
* Sonar cpp:S3519 ([58bcfbd](https://github.com/philips-software/amp-embedded-infra-lib/commit/58bcfbd3380669647a1a62a31332fb28971fb1dd))
* Sonar cpp:S5018 ([291443f](https://github.com/philips-software/amp-embedded-infra-lib/commit/291443f743ce58607956cdf2fbab232792bc81ac))
* Sonar cpp:S912 ([3063057](https://github.com/philips-software/amp-embedded-infra-lib/commit/30630579ab98341fc4f3523fed77c398b89a696e))
* Sonar cpp:S3491 ([bfc763e](https://github.com/philips-software/amp-embedded-infra-lib/commit/bfc763e8ccc09b7556d4482901e94dff357fb2e1))
* **TestJson:** Warning on signed overflow ([45d7ef2](https://github.com/philips-software/amp-embedded-infra-lib/commit/45d7ef2a5d699e9ccb8ff0881fe67562ebafdcda))

## [1.3.0]

### Changed

- hal/interfaces/AnalogToDigitalPin; increased ADC results to int32_t
- services/network/Multicast.hpp; added DatagramExchange to interface, on BSD/WinSock implementations we need the actual socket to join a multicast group

### Fixed

- services/network/ConnectionMbedTls; On CloseAndDestroy, empty buffers before forwarding close request
- services/util/Terminal; fixed crash by using services::Tracer to write data to the console, synchronously

### Added

- .travis-ci.yml; Travis-CI build pipeline
- .gitattributes; Ignore external vendor packages in language analysis on GitHub
- https_client example
- services::HttpClientJson; base class to easily interact with REST services exposing large payloads. Uses infra::JsonStreamingObjectParser
- services/network/ExclusiveConnection; only allow one active connection at a time
- protobuf/protoc_echo_plugin: Support enums
- hal::UartWindows; hal::SerialCommunication implementation for Windows serial port
- services::SerialServer; TCP/IP <--> UART bridge, see [serial_net](examples/serial_net) example
- services::WebSocketClientConnectionObserver; WebSocket client support
- services::WebSocketServerConnectionObserver; WebSocket server support
- Support for Linux host builds with GCC

## [1.2.0]

- Initial open source version of amp-embedded-infra-lib
