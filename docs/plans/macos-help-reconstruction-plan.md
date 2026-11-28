# macOS C++版のヘルプ再構築計画

2026-11-28（日本時間）。DirectMusic Producer 5.3.0.900の同梱ヘルプを参照し、macOS C++版の `Help > Contents` から、制作手順、エディターやトラックの説明、Propertiesの各設定をオフラインで調べられるようにする。原版の全トピックを棚卸しした上で、現在のHelpウィンドウを拡張する。最初に **Pattern Trackの編集からPattern Track Propertiesの設定まで**を一通り案内し、その後、各分野の記事と互換性情報を揃える。[継続作業用プロンプト](macos-help-reconstruction-prompt.md)

この計画は `apps/desktop` のヘルプを対象とする。アプリ全体の実施順と機能の受入条件は現行WGUI計画に従う。ヘルプ調査で見つけた機能差は対応するWGUIケースまたは後続課題に結び付け、記事には利用者が現行Releaseで実行できる操作を記す。[現行WGUI計画](macos-windows-gui-followup-9ceedcdd-plan.md)

## 比較基準

原版の資料は `dmusprod.chm`。CrossOverの `DMP-Research` ボトルにあるファイルのSHA-256は `cc99ff2d87602444c0f9962fe1685e5f0899b49ef3562ba7eae6bae977c13eed` で、過去の展開記録と一致した。同記録には展開863ファイル、HTML 586件、GIF 252件がある。HTMLの件数には案内ページなども含まれるため、記事数の基準は目次・索引・文書内リンクを突き合わせて決める。[原版Helpの記録](../../legacy/windows/docs/analysis/original-gui/ui-14-help.md)

| 環境 | 確認済みの範囲 |
| --- | --- |
| CrossOverの原版 | 原版本体のHelp窓で目次と `Overview` の本文を観測した。同じボトルのHTML Helpビューアーで `dmusprod.chm::/htm/patterntrackproperties.htm` を直接開き、見出し、リンク、設定表が表示された。[本体のHelp窓](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/cpp-three-way-comparison.n3bATz/crossover-producer-help.png>) · [Propertiesの記事](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/cpp-three-way-comparison.n3bATz/crossover-pattern-track-help.png>) |
| UTMのWindows XP原版 | `Producer Research Original` のTrack Surveyを表示した状態から `Help > Contents` を開いた。目次を展開し、キーワード索引で `Pattern Track Properties` を選んで英語本文と設定表を表示した。[Propertiesの記事](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/cpp-three-way-comparison.n3bATz/utm-xp-pattern-track-help.png>) · [XPの実行環境](../development/original-producer-utm-xp-2026-11-23.md) |
| 現在のmacOS C++版 | 独立したモデルレス窓に、目次・Index・Search、本文リンク、Back／Forward、Hide／Showがある。収録はホームと6記事。目次は一階層で、F1はContentsと同じ入口。閉じると元の編集へ復帰する経路がある。[HelpWindow](../../apps/desktop/src/appearance/HelpWindow.cpp) · [メニューとフォーカスの実装](../../apps/desktop/src/Main.cpp) · [GUI-06Dの回帰基準](../development/reconstruction-gui-help-2026-11-12.md) |

原版で実際に操作した結果（O）、同梱ヘルプの記述（D）、macOS版で確認した結果（L）、macOS向けの設計判断（I）を記録する。F1の文脈、履歴、検索、印刷、フォントの細かい操作は、必要な箇所をケースごとに追加観測する。未観測箇所は既存資料と現行実装から暫定仕様を決め、追試条件を残す。[参照基準](../reference/directmusic-producer-macos-baseline.md)

## 記事と画面の設計

- **記事の範囲。** 目次の各項目、索引の参照先、本文から辿れる独立トピックを台帳に載せる。各項目に原版内のパス、見出し、対応先の記事ID、現行版での実装状況、確認方法を記す。重複・別名は対応先にまとめる。Windows固有、部分対応、未対応の操作には、意味と制限を説明し、現行版に使える手順があれば示す。
- **記事の書き方。** 原版の説明を調査資料として使い、C++版の手順・設定表・用語説明を新たに書く。英語版と日本語版は記事ID、見出しID、リンクを共有する。設定名は各表示言語のアプリに合わせ、原版の英語索引語は両言語で使えるようにする。製品に組み込む図には現在のmacOS版の画面や自作の図を使う。原版のCHM、抽出したHTML・画像、原版画面の証拠は、作業領域で参照する。
- **収録方法。** `apps/desktop/assets/help/` にUTF-8の構造化データを置き、記事と目次のID、見出し、索引語、内部リンク、本文のブロックを管理する。記事IDと見出しIDは並び順から独立させる。同じデータから目次、索引、本文検索を作り、CMakeでアプリに同梱する。C++20と固定JUCE 9.0.5でローカル表示し、既存の `HelpWindow` とメニュー経路を使う。[リポジトリ構成](../architecture/repository-layout.md)
- **閲覧操作。** モデルレス窓、目次の階層、索引の絞り込み、本文検索、関連リンク、Back／Forward、ナビゲーションの表示切替を備える。通常幅では目次と本文を並べ、狭幅ではナビゲーションの表示切替と折り返しで本文幅を確保する。見出し、表、手順、リンクをキーボードとVoiceOverで辿れるようにする。印刷と文字サイズにはmacOSの操作に沿った入口を用意する。
- **呼び出しと復帰。** `Help > Contents` から目次と記事へ入れるようにし、F1は観測結果を踏まえて、対応を定義したエディター・選択・Propertiesから関連トピックへ案内する。文脈の対応がない場合はヘルプホームを表示する。Helpを閉じたら有効な元の編集欄へフォーカスを戻す。編集画面がすでに閉じている場合はアプリの有効な作業対象へ戻す。

## 実施順とケース別の受入条件

| ケース | 作業と受入条件 | 状態 |
| --- | --- | --- |
| **HELP-01 比較と棚卸し** | 固定CHMから目次、索引、リンク先の台帳を作成する。原版の表示順と記事の対応を記録し、C++版の現行7ページと既存のGUI-06Dを照合する。両原版で採取済みの画面を引き継ぎ、追加観測が必要な操作と出典を記録する。Pattern Trackを最初の一式に割り当てる。 | 受入済み。[台帳と確認記録](../development/macos-help-01-2026-11-28.md) |
| **HELP-02 ビューアーとPattern Track** | 記事データをコードから分け、見出し・段落・表・箇条書き・内部リンクを備えた本文と階層目次を使う。最初の記事はPattern Track本体、Pattern Track Properties、Track Group Assignment、Flags、PatternとPart、VariationとCC。 `Track Survey` または同等の作業コピーで、トラックを開く手順、設定項目と単位、関連リンクをReleaseの実画面と照合する。 | 受入済み。[記事とReleaseの確認](../development/macos-help-02-2026-11-28.md) |
| **HELP-03 索引、検索、文脈と復帰** | タイトル・索引語・本文で対象記事に到達できるようにする。英語と日本語の代表語、0件、同名候補、別名からの到達、記事・見出し間の履歴とスクロール復元を試す。F1はPattern Track、Properties、別種のエディター、文書なしで試し、開閉後に元の入力位置と選択が復帰することを確認する。 | 受入済み。[索引・検索・2文書での復帰の確認](../development/macos-help-03-2026-11-28.md) |
| **HELP-04 全分野の記事** | 台帳に従って、導入・サンプル、Projectとワークスペース、Transport・録音・書き出し、各エディターとトラック、配布と互換性、キーボードとアクセシビリティを分野単位で収録する。既存6記事も新しいデータと照合する。各分野の代表手順をReleaseで操作し、設定名、入力条件、結果、制限を記事へ反映する。 | 受入済み。50記事、原版586件の対応先を確認。[記事と分野別の照合](../development/macos-help-04-2026-11-28.md) |
| **HELP-05 統合と配布の受入** | 標準幅・狭幅・本文拡大、キーボード・VoiceOver、ナビゲーション切替、本文リンクと履歴、印刷ダイアログを検証する。既存GUI-06Dと2文書での編集復帰を再試験し、展開したarm64 Releaseで素材を追加取得せずに全機能へ到達できることを確認する。 | 受入済み。[VoiceOver・編集復帰・オフライン配布候補](../development/macos-help-05-2026-11-28.md) |
| **HELP-06 日本語表示** | アプリの表示言語に合わせ、記事と閲覧操作をローカライズする。英語版と同じ記事・見出しに到達できること、日本語の本文を検索できること、原版の英語索引語からも日本語記事を開けることを確認する。 | 受入済み。[日本語・英語のRelease照合](../development/macos-help-06-2026-11-28.md) |

### 最初の操作確認

1. `Track Survey` のPattern行を展開し、 `Help > Contents` からPattern Trackの記事へ進む。索引と検索からも同じ記事へ到達する。音符・カーブの例には、 `SSBird.sgp` から確認できる操作か、来歴を記録した合成素材を使う。
2. Pattern Track Propertiesの記事で、Track Group Assignment、Flags、Pattern、Partの役割を調べる。Lengthの小節単位、Time Signature and Grid、Reset Variation Order on Play、PartのPChannelなどを、Releaseの実際の入力欄と照合する。関連項目に移動し、Backで設定表の位置へ戻れることを確認する。[原版のPattern Track調査](../../legacy/windows/docs/analysis/original-gui/seg-14-pattern-style.md) · [現行のPart／PartRef照合](../development/wgui-14-01-2026-11-20.md)
3. 2文書を開き、片方の入力欄に未確定の編集を残してHelpを開く。Helpを閉じた後の文書、選択、入力欄と、Return／Escによる確定・取消しを確認する。Helpの開閉だけで保存済みファイルやUndo履歴が変化しないことを照合する。[GUI-06Dの復帰試験](../development/reconstruction-gui-help-2026-11-12.md)

## 完了条件と作業記録

- 原版台帳の全項目に記事、統合先、または互換性説明への対応があり、未分類・執筆待ちが0件。対応機能は制作中に参照できる手順と設定説明を持ち、原版固有の操作は現行版での扱いが分かる。
- カタログのID重複、目次の参照先、記事内リンクと見出し、索引の対象、同梱リソースを自動検査する。固定JUCEからのarm64 Release構成・コンパイルとCTest、展開したアプリのオフラインGUIでHELP-02〜05の受入を確認する。実機観測、資料からの判断、Mac GUI、CTestの結果を記録する。
- 各ケースの受入・保留・追試条件を `docs/development/macos-help-<ケース番号>-<日付>.md` に残し、この計画の状態を更新する。採用した候補、入力、証拠を紐付け、別チャットから続けられるようにする。原版の追加確認ができない部分は、採用したmacOS版の仕様と追試条件を残し、独立した作業を進める。
- ビルドと比較資料は外部ディスクの手順に従う。進行中の展開物と作業コピーはRTL9210B-CG、必要なローカル代替は `build/` と `local/`、完了した大容量証拠はCT2000X8に置く。原版素材を使わずに動作を検証する公開fixtureは、生成条件とともに `tests/fixtures/` に置く。[外部ディスクの開発手順](../development/external-storage.md) · [開発環境](../development/building.md)
