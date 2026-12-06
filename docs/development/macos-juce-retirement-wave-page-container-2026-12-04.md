# Wave Propertiesのページ配置

標準のWave文書、Wave項目とWave Track Propertiesで、選択したページの表示、位置、フォーカス切替をアプリ側で管理する。ページの管理から `juce::TabbedComponent` を外した。選択入力は既存のタブバー、描画はReskia、狭幅一覧はAppKitを使う。[ページの実装](../../apps/desktop/src/editors/WavePropertyControls.cpp)

署名済みarm64展開候補は `0792cef8634e49ba7aa689c9d9ae2df4a8c51b8e34737f7c39470963d889f7f0`、ZIPは `c5cb731d9eeba2cb154ff0b62cca7130f09018a9385f44a63966b944ca530acb`。標準160件と比較159件のCTestが通過した。描画専用59オブジェクトのJUCEヘッダー参照は0件。標準リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[署名候補と監査](../../local/juce-retirement-dec01/appkit-wave-page-container-signed.wyWecy/) · [外付け保管台帳](../../local/external-storage/juce-retirement-wave-page-container-2026-12-04.tsv)

英語2×と日本語1×で狭幅一覧を開き、Esc、ReturnでPerformance、マウスでVariations、再拡幅後の選択を確認した。日本語ではWave文書とWave項目の初回描画失敗から復旧した。英語2×は7状態のAXが先行と一致した。5状態で切り出した1,478,640画素が一致し、一覧の再表示中の2状態は最大チャンネル差6と5だった。[画素とAX](../../local/juce-retirement-dec01/appkit-wave-page-container-proof.eZ1H1l/comparison.txt) · [日英の窓と一覧](../../local/juce-retirement-dec01/appkit-wave-page-container-proof.eZ1H1l/)

日本語でのWave項目 −6.15 dB、Wave TrackとWave Partの各 −26.34 dBを保存し、別起動で確認した。保存SGPは先行と全バイト一致した。SHA-256は `92467c6c4520de5d53d1e806adbfefad02da15039ec592824d4a3cb8d26d6794`。[保存と別起動](../../local/juce-retirement-dec01/appkit-wave-page-container-proof.eZ1H1l/gains/verified-wave-direct/)
