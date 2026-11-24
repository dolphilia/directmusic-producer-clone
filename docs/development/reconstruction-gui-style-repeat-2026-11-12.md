# Style Trackの反復Variationと後続Band

2026-11-12（日本時間）。GUI-05EのStyle TrackをmacOS arm64のReleaseで照合した。原版HelpのTrack Group Assignment・Flags・Seed Variationsの順を使い、固定Seedでループごとの選択を進める。試験用Projectは、Random RowのPartを1つ持つStyle、3小節のSegment、第1小節を2回折り返す設定、2つのDLSプログラムで構成した。[原版Helpと調査範囲](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-style.md) · [DirectX SDKのGUID_SeedVariations](https://documentation.help/DirectMusic/guidseedvariations.htm) · [合成入力](../../local/evidence/gui05e-style-repeat/fixture.cpp)

| Releaseの操作 | 確認結果 |
| --- | --- |
| FlagsでEnable Playをオフにして演奏 | 保存した `trkx` は `0x28`。10.000秒で自然終了し、Core Audio callbackのDLS／非ゼロは0 frames |
| Enable Playを戻し、Seed 321を保存 | 保存したFlagsは `0x38`、SeedはEnableオンで321 |
| 第1小節のLater Bandを編集 | 物理位置384 ticksのPChannel 1を左から右へ変更した。初期Bandは左・Program 0、後続Bandは右・Program 1。参照元StyleとDLSは編集前のSHA-256と一致した |
| 先頭から演奏してWAVを収録し、別起動で再演奏・再収録 | いずれもLoop 2を経て10.000秒で自然終了し、DLS／非ゼロは各120,000 frames。演奏開始から480,000 framesのPCMが全バイト一致した |
| 全区間と範囲を48 kHzで書き出し | ループなしの288,000 framesから切り出した108,000〜204,000 framesと、対応する範囲WAVの全サンプルが一致した |

固定Seed 321で、5回のPatternのVariationは **1 → 2 → 3 → 1 → 3**。第1小節の発音は左で始まり、12,000 frameのBand変更で右へ移った。すでに発音していた音符のサンプル値は終了まで1106。後続の音符はProgram 1の−2208を使った。第1小節を折り返すと初期Bandに戻り、第2小節以降は後続Bandを引き継いだ。収録はCore Audioへ送るミックスで行い、音響録音・聴取はR0-04に残る。[独立読取](../../local/evidence/gui05e-style-repeat/verify.py) · [照合結果](../../local/evidence/gui05e-style-repeat/verified.json) · [別起動のcallback](../../local/evidence/gui05e-style-repeat/reopened.json)

再生前に音符のVariation所属とBandの時刻・音源を準備する。callbackはPattern境界で既存のVariation規則を進め、ループでは選択履歴を引き継ぐ。新しい演奏は保存したSeedから始まる。WaveのPattern同期には現在選択されたPChannelのマスクを使う。Band変更では以後のNote Onに新しい音源・プログラムを適用し、定位と音量はPChannelに反映する。MacのSeed無効時は既定の決定的な値を使う。原版のシステム時計によるSeed、Flagsの全項目、Seedの設計用バイト列との互換はGUI-07で差を記録する。[SDKのSeed設定](https://documentation.help/DirectMusic/guidseedvariations.htm) · [外部Styleの設定・保存](reconstruction-gui-style-track-2026-11-12.md)

Debug／ReleaseのCTestは各141件、core ASan／UBSanは140件が成功した。新しい回帰試験はRandom Rowを2回のループにまたがって検査し、再演奏のPCM、発音中のBand変更、次のPatternでのBand引継ぎ、範囲書き出し、Flagsの無効化を確認する。[回帰試験](../../tests/segment_ref_tests.cpp)
