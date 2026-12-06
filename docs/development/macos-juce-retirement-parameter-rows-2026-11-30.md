# 横TimelineのParameter ControlとEchoの曲線

2026-11-30、macOS arm64 Release。展開候補の実行ファイルSHA-256は `04f8cc382e26a28a827a1f9f66fa5bafa4415e30955c582f2c08c475ddb4ac84`、ZIPは `bd44d4fed5613b11496725ace8405a7af5c58db2b026f048e85f8e8a7df93517`。固定Reskiaと署名を確認し、CTest 160件が成功した。先行候補は実行ファイル `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。[先行候補の識別と環境](macos-juce-retirement-baseline-2026-11-30.md)

英語1280 pt・2×で、素材から試行ごとに独立した作業コピーを作った。両候補は `PRODUCER_APPKIT_WINDOWS=1`、`PRODUCER_RESKIA_CONTROLS=1`、`PRODUCER_RESKIA_EDITORS=1`、`PRODUCER_APPKIT_RESKIA_FRAME=1`。試作は `PRODUCER_NATIVE_PARAMETER_ROW=1`。先行候補と同じ本体の操作、専用PNGと通常撮影を確認した。曲線・ハンドル・時刻ラベル・要約のピクセルには専用NSViewのReskiaとSkParagraphを使い、座標と入力操作は既存Timelineを共有する。Propertiesと欄外の共通部品は既存経路。

| 素材 | Project SHA-256 | Segment SHA-256 |
|---|---|---|
| `Param Proof.pro` と `Velocity Arrangement.sgp` | `5e1823df85497975f85a51761dbbc87e9db2594fa1d7eb47a01dc880f03e9fe4` | `474a7a7009da1a41210759ba3c9e5707fc7f949e8ad32d447f3dcdfe7834f8c0` |
| `Case.pro` と `SfxAlarm.sgp` | `8c6a27cef1f122f5672b442a81f74af5d1eca099155666d4676ee1b5bcaf583f` | `df142a256145a7e98e9e8d3b6d1608bcabbb0f07cbcb1a5e8c7cd01ba9b1562b` |

Velocity用の `Velocity PCM.dlp` は `b0e6fcc0d01496a2adf6b53429d4bd17c4ffcbb8151450bfecf6622d8d68e89d`、UI設定は `adcde889903299326cbc6beec55d8269a53eda65a53926e2c20924b54ca4ca1e`。Echo用の `SfxAlarm.wvp` は `2ce761c2898831ae0ec26c5d0b314fe18147c04e9342cfaf7d11e0b4317498cf`、UI設定は `469b63f3c3b3e9b3c43f7eec623df17decaaa6ba9fd3e434722ebf3bab4a351c`。

## 通常操作と保存

- Velocityの既存曲線をクリックし、F11からTypeの一覧を開いてEscで閉じた。Start Valueを0.25→0.40に変え、End Valueの0.75とDurationの1,536 tickを保持した。Save File→Undo→Save Fileで編集前のバイト列に戻り、Redoと別プロセスで0.40を確認した。独立RIFF解析で `prcc` の開始値の3バイトだけが変わった。両候補の編集済みSGPは `e056bed64f110fe9855aca793f0ede3c3c150febcb816d58d88b89a72154ae27`。
- Clock TimeのEcho1:WetDryMix曲線をクリックし、F11で表示開始458 msと終了値55を確認した。開始値25→26を確定し、Undo／Redo、保存と別プロセスを比較した。 `prcc` の2項目のうち物理時刻704〜1,720を持つ項目の開始値1バイトが変わり、Feedbackの値とその他のチャンクは保持した。Echo1のボタンで81 ptの2行が21 ptの要約に変わり、再展開後も編集済みファイルが一致した。保存SGPは `73a95a3420976931d8cc68bca6b690796862f8380945a9e7f3fb41d7fd880c34`。
- 同一座標から操作して同じ曲線と項目を開き、選択と折りたたみのAX状態・範囲を確認した。Velocity編集後の曲線領域では48,048画素中178にRGB差があり、最大36。下の罫線1,092画素は差0。Echo編集後の曲線領域は48,900画素中1,321に差があり、最大161。先頭の罫線450画素は差0。Echoのヘッダーと曲線の輪郭差は画像に残し、操作範囲・行高の照合と別に扱う。

## 音声と証拠

Velocityの0〜6,144 tickは48 kHz・16-bitステレオ384,000フレーム。先行と試作は編集前 `39e52b68d5c2153ffc3cf2a33acda29d44f70bcd18222b46437908b710297145`、編集後 `d25ddfe064d1976f0c48134db15b60cbdcfe4147e4a5bab5fe2318d6e8cd4357` で各ペアが全バイト一致した。Echoの同じ開始位置からの0〜2,248 tickは70,237フレームで、両候補の編集前・編集後の4本とも `2a235dc21d08c6f10566a94086ef324b41f9e57c4fd53730ddb1723dc712983c`。この範囲書き出しはEchoの値変更による可聴差の確認に使えない。

証拠は外部ディスクの `scratch/juce-retirement.ve8TlH/parameter-row-tests/` と `echo-row-tests/`。各 `edit` と `reopened` に通常画像、AX、ログと保存ファイルがあり、`parameter-row-tests/verify.json`、`pixels.json`、各試験の `wav.json` が比較結果。Velocity別起動の専用PNGは `a8bd42a1afcbc47ee14ab259b1a88eb0587a0883153b364f8b10ca9046e71bf9`、Echoは `554beb9c976d4c21d140bcdc2ee9a4f849bd50d8fe1915f8476fe3f50f61f28f`。

試験中のCore Audioデーモンは起動時に応答しなかった。両候補で同じ診断用ライブラリを読み込んで音声デバイスを外し、GUIとオフラインWAVを比較した。Core AudioでのVelocityのDLS切替・Echoの時変効果、Music TimeのEcho、曲線ドラッグと複数曲線、言語と倍率の行列を引き継ぐ。[音声デバイスと切り離し条件](macos-juce-retirement-warnings-2026-11-30.md#単一ボタンの提示の追試)
