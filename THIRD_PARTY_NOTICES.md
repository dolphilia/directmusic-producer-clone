# Third-party software

## JUCE

- Source: https://github.com/juce-framework/JUCE
- Version: 9.0.5
- Fixed commit: `d60b7a78030661574a615b586d9325ba7a7fa7dd`
- Copyright: Raw Material Software Limited and the contributors identified in the source.
- Dual licensing: AGPLv3 or the commercial JUCE licence. See the supplied [LICENSE](third_party/JUCE/LICENSE.md) and [dependency inventory](third_party/JUCE/JUCE.spdx.json).

The source and its notices are retained in the submodule. This local development build uses the publicly available source under its open-source terms; it does not purchase or claim a commercial licence, or assign a licence to the pre-existing recovery material. An external distribution must include the corresponding source/notices required by the applicable licence or use an appropriate commercial licence.

No original Microsoft executable, DLL, Windows font or GM sound bank is bundled with the new application. The small legacy test inputs remain reference inputs in `legacy/windows/Q1DlsOracle/` and are not automatically installed into the application.

## GeneralUser GS

- Author and distribution page: [S. Christian Collins](https://schristiancollins.com/generaluser/)
- Version: 2.0.3, documentation revision 6, from [fixed packaging commit](https://github.com/mrbumpy409/GeneralUser-GS/tree/684543d5e5efaef08d02be50dcda8d552478fa60)
- License: [GeneralUser GS License v2.0](https://github.com/mrbumpy409/GeneralUser-GS/blob/684543d5e5efaef08d02be50dcda8d552478fa60/documentation/LICENSE.txt)
- `GeneralUser-GS.sf2` SHA-256: `9575028c7a1f589f5770fccc8cff2734566af40cd26ed836944e9a5152688cfe`

The desktop build verifies the source archive hash and includes the unmodified bank and its license under `Contents/Resources/SoundFonts/`. The license describes the permitted use of the bank and the provenance of its samples.

## VST 3 SDK

The plug-in host uses the VST 3 SDK distributed in the fixed JUCE submodule. The Steinberg SDK is licensed under the [MIT License](third_party/JUCE/modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt), which is included under `Contents/Resources/VST3-SDK/`.

## Clay

The macOS desktop application and the C prototype GUI use Clay [v0.14](https://github.com/nicbarker/clay/releases/tag/v0.14) at commit `b25a31c1a152915cd7dd6796e6592273e5a10aac`. CMake verifies the upstream source archive against SHA-256 `1cba69296adf4efb57dbabc46076f0d50912319ed703d372c655e6a45c47129d`. The [zlib/libpng license](https://github.com/nicbarker/clay/blob/b25a31c1a152915cd7dd6796e6592273e5a10aac/LICENSE.md), copyright 2024 Nic Barker, is included under `Contents/Resources/Clay/`.

## Reskia

The C prototype and the macOS C++ desktop use Reskia at commit `b7e15639ead362c657bc63224b20539c536ae0b5`. The C++ desktop bundles the library in `Contents/Frameworks/` and the BSD 3-Clause license for the Reskia-specific and Skia-derived code in `Contents/Resources/Reskia/`. [Pinned source license](https://github.com/dolphilia/reskia/blob/b7e15639ead362c657bc63224b20539c536ae0b5/LICENSE)

## libcocoa

The macOS desktop uses libcocoa through the C libraries that provide native file and window services. The build uses the commit recorded in `ProducerLocalLibraries.cmake` and includes the MIT license, copyright 2025 dolphilia, in `Contents/Resources/libcocoa/LICENSE`. [Source acquisition and migration record](docs/plans/macos-libcocoa-adoption-plan.md)
