# 単一Track Group Assignmentの埋め込みpeer退役

Parameter Control、Sequence、StyleのTrack Group Assignment本文と操作を、浮動PropertiesのAppKit窓へ直接載せた。Parameter Controlでは従来のように一覧が収まるときは親窓内に表示し、SequenceとStyleでは独立したAppKitパネルを使う。共用するReskiaの枠・一覧を通常表示と診断PNGに使い、既存のTrack Groupの更新と履歴に接続した。[実装](../../apps/desktop/src/editors/NativePropertyRows_mac.mm)

| 署名候補 | 展開したarm64実行ファイルのSHA-256 | ZIPのSHA-256 |
| --- | --- | --- |
| 単一Track Group本文 | `65156e5d579503e5e4277dadd54e0009c34b8b468756fe280407f6e38e31b780` | `01637360f05e28dab68c2db3dd1b6ef043baa435a7137f972e74adf64482a96c` |
| SequenceとStyleの見出しフォーカス修正を含むObject候補 | `7b80920fc706813e848290f0f16d810dfcd9967445773364f7495828ec58c41d` | `eeb66085cdea409fc176ede39ceaf36a98228b77a1e05a82eac5c7528784d484` |

両候補で標準160件と比較159件のCTestが通過した。単一Track Group本文の候補と作業証拠をCT2000X8に保管し、265件と737件のファイルのハッシュおよび展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-single-track-group-2026-12-05.tsv)

- `Param Proof.pro` の `Velocity Arrangement.sgp` で、日英の1×／2×、32行目までのスクロール、Escと欄へのフォーカス復帰、Group 2の確定、Undo／Redo、別起動を確認した。Flagsとの往復で本文が切り替わり、再び一覧を表示できた。英語で親窓と一覧の診断PNGを取得した。初回失敗と同一画面での2×→1×→2×の失敗注入後もGroup 2を保存・復元できた。[英語の画面とAX](../../local/juce-retirement-dec01/appkit-native-single-track-group-proof.sJVXke/candidate-parameter-en/) · [日本語とFlags往復](../../local/juce-retirement-dec01/appkit-native-single-track-group-proof.sJVXke/candidate-parameter-ja/) · [倍率変更後の復旧](../../local/juce-retirement-dec01/appkit-native-single-track-group-proof.sJVXke/candidate-parameter-resize/)
- `EditPosition.sgp` のSequenceは一覧のマウス押下時にGroup 2を確定し、解放前に閉じた。 `External Style Segment.sgp` のStyleは選択を下キーで移動し、Returnで確定した。両方でEsc、欄へのフォーカス復帰、Undo／Redo、別起動、独立一覧と親窓の診断PNGを確認した。フォーカス修正後、英語2×の閉じた欄・ラベル・説明と開いた一覧は、それぞれ先行候補と画素・AX矩形が一致した。[Sequence](../../local/juce-retirement-dec01/appkit-native-single-track-group-proof.sJVXke/final-sequence-en/) · [Style](../../local/juce-retirement-dec01/appkit-native-single-track-group-proof.sJVXke/final-style-en/)
- 両候補の保存SGPは先行と一致した。独立RIFF検査では該当の `trkh` のグループ値だけが1→2になった。SHA-256はParameter `4903ac236…`、Sequence `52889a280…`、Style `beb3cc89…`。Parameterの0〜6,144 tickの48 kHz範囲WAVは384,000フレームで先行と全バイト一致した。Core Audio callbackのDLS生成は初回15,360フレームで、2回のStop後のピークは0だった。[RIFF検査](../../local/juce-retirement-dec01/appkit-native-single-track-group-proof.sJVXke/track-group-saved.py) · [WAVとCore Audio](../../local/juce-retirement-dec01/appkit-native-single-track-group-proof.sJVXke/audio/)

物理ディスプレイ間の移動と音響録音・聴取は統合試験へ引き継ぐ。
