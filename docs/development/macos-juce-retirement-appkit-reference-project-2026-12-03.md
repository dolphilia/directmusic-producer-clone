# 参照Projectを開くAppKitパネル

macOS標準の「Open Reference Project」から `NSOpenPanel` を直接開く。AppKitがパネルを表示し、確定したファイルのパスを既存のProject読込みへ渡す。対象は `.pro` で、一覧のファイル種別指定に加えて確定時に拡張子を検査する。比較構成の同入口は既存のFileChooserを使う。[パネルと入力検査](../../apps/desktop/src/appearance/AppKitFilePanel_mac.mm) · [参照Projectの入口](../../apps/desktop/src/Main.cpp)

先行の標準候補は `9db2d2e86734737684468cd8e2ce7ddf2ca22bd4b4f95729f776937c7a7a7790`。新しい署名済みZIPから展開したarm64候補は `b7684b79921a813952e721bc0d9e8dfdc312588068e36adfa5d6d41a4eeccbe0`、ZIPは `29c7cdd5e52fa57a22391c46a9d60b2b2a53d03765d45c410d8be32fa04a21f0`。標準160件と比較159件のCTestが通過した。候補253ファイル、証拠98ファイルおよび展開候補の署名を保管先と照合した。[候補とCTest](../../local/juce-retirement-dec01/appkit-reference-project-filter-signed.wcICNw/) · [保管台帳](../../local/external-storage/juce-retirement-appkit-reference-project-2026-12-03.tsv)

初回候補では、一覧で無効に見える合成テキストファイルにも、パスを直接指定するとOpenが有効になった。新候補では確定時にAppKitが英語または日本語の警告を出し、警告を閉じて同じパネルに戻る。英語2×と日本語1×で警告後に `Tempo Study.pro` を選び、`Meter Study.pro` に参照として追加し、Fileメニューの項目から解放した。初回のEscでは参照が追加されず、参照素材の試験前後のハッシュも一致した。日本語試験後は2×に復元した。[英語2×](../../local/juce-retirement-dec01/appkit-reference-project-accepted.b7684b79.Pytg6kWl/accepted-en2/) · [日本語1×](../../local/juce-retirement-dec01/appkit-reference-project-accepted.b7684b79.Pytg6kWl/accepted-ja1/)

先行では取消しと通常表示を採取した。パス指定後はフォルダー一覧の読み込みが続き、この実行では登録の比較まで進まなかった。次は同じAppKit実装を、文書を開く、Projectへの複数挿入、MIDI・Waveの読込みへ展開する。[先行の画面](../../local/juce-retirement-dec01/appkit-reference-project-accepted.b7684b79.Pytg6kWl/reference-en2-retry/)
