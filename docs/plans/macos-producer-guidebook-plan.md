# macOS版DirectMusic Producer ガイドブックの調査と執筆計画

2026-12-09。調査対象はmacOS C++版のソース `3a660045bfdf`。初めて制作する人、MIDIやDAWの経験者、旧Windows版の素材を引き継ぐ人を想定する。読者の到達点は、外部プラグインを購入せずに曲を作成・保存し、別起動で再演奏して、用途に合う形式で渡せること。応用編では、演奏中に変化する伴奏・音色・切り替えを自分で組み立て、問題箇所を特定できるようにする。

[初版原稿](../guides/producer/guidebook.md)では、制作順に章を読み進める経路と、操作や症状から該当箇所へ飛ぶ経路を設けた。日本語UIを本文の基準とし、見つけにくい操作には英語表記も添える。HALion専用手順の詳説は既存の[HALion利用ガイド](../guides/halion/README.md)に集約する。

## 調査結果

| 調査した資料 | 収録範囲と執筆上の判断 |
| --- | --- |
| [日本語カタログ](../../apps/desktop/assets/help/catalog_ja.json)・[英語カタログ](../../apps/desktop/assets/help/catalog.json) | ホームを含めて各50トピック。両言語は同じ記事IDを持つ。単項目の説明を、準備、操作、期待結果、保存・確認までつなげる。記事本文で確認できる制限は該当手順に添える。 |
| [日本語UI文字列](../../apps/desktop/src/appearance/JapaneseText.inc)・[メニュー構成](../../apps/desktop/src/appearance/MenuModel.cpp) | UIラベルの基準。例としてHelpの「MIDI・演奏オプション」に対応する現行メニューの表示は「MIDI・再生設定…」。原稿では参照元の訳語よりも製品メニューを優先する。 |
| [トラック追加画面の実装](../../apps/desktop/src/editors/SegmentCreation.cpp) | 追加できる17種類を付録に載せ、追加画面の名称と操作を説明する章を対応させた。 |
| [先行再構築の配布候補](../development/reconstruction-r7-distribution-2026-11-12.md)・[12月6日の統合受入](../development/post-juce-final-acceptance-2026-12-06.md) | Project、編集と再演奏、各エディターの受入、現行UIに近い操作・VoiceOverの根拠。各記録の対象ビルドと試験方法を継承する。 |
| [SoundFont](../development/soundfont-2026-11-22.md)・[プラグイン音源](../development/plugin-instruments-2026-11-22.md) | 既定音源、明示DLS、PChannel単位のVST3/AU、プラグイン状態保存と欠落時の挙動。AUv3は登録・発音の実績を別に扱う。 |
| [HALion利用ガイドの検証](../development/halion-guide-verification-2026-12-08.md)・[拡張Releaseの統合受入](../development/halion-expansion-release-acceptance-2026-12-08.md) | 共有ラック、専用パラメーターレーン、奏法、Note Expression、追加出力は一般ヘルプの音源説明から補う。HALion 7とSonic 7の配線・先読み条件を製品別に示す。 |
| [原版参照基準](../reference/directmusic-producer-macos-baseline.md)・[原版ヘルプの台帳](../reference/original-help-topics.tsv) | 旧Windows版5.3.0.900の用語、挙動、読込時の照合に使う。動作を観測した範囲、ヘルプや形式から分かる範囲、Mac実装、推定を資料上で追えるようにする。原版CHMの文章・図版は転載しない。 |
| 隣接する `reml-main/books/README.md` と `scripts/books/{pdf.mjs,print-pdf.mjs,print.css}` | Remlの工程はMarkdownをHTMLに変換し、Playwright経由のChromiumでA4に印刷する。和文フォント、余白、柱・ノンブル、目次、PDFしおり、タグ、横はみ出し検査を引き継ぐ。この環境で使えるMarkdown変換器に合わせる。 |

## 章立てと根拠の割り当て

同梱記事のIDは各トピックの主な掲載先を示す。再生条件など章をまたぐ話題は本文にも相互参照を置く。50件を一度ずつ主掲載先へ割り当てた。

| 章 | 読者の作業と原稿の根拠 | 同梱ヘルプID |
| --- | --- | --- |
| 1. 制作環境と作業画面 | 既定音源とオーディオ出力を確認し、Tree、エディター、プロパティ、ヘルプへ移動する。[統合受入](../development/post-juce-final-acceptance-2026-12-06.md) | `home` `concepts` `workspace` `playback-devices` `keyboard-and-accessibility` |
| 2. 4小節の曲を作る | 同梱音源で2パートを入力し、別起動とWAVまで進む。[セグメント作成](../development/reconstruction-gui-segment-creation-2026-11-11.md)・[既定音源](../development/soundfont-2026-11-22.md) | `getting-started` `quick-lesson` |
| 3. プロジェクトと保存 | 編集対象、パス、GUIDと埋め込みを切り分け、参照切れから復旧する。[2文書の保存と閉じる操作](../development/reconstruction-gui-document-close-2026-11-12.md)・[S6](../development/reconstruction-r7-s6-2026-11-12.md) | `projects` `document-properties` |
| 4. タイムラインとMIDI編集 | 時刻、スナップ、トラックグループ、音符、CC、テンポ・拍子を実例で比較する。[音符編集](../development/reconstruction-gui-note-editing-2026-11-11.md)・[6/8と横スクロール](../development/reconstruction-r7-timeline-2026-11-12.md) | `segment` `timeline` `segment-settings` `sequence-track` `sequence-controller-curves` `segment-tempo-meter` `track-group` `track-flags` |
| 5. 音色セットと音源 | Bandで同じPChannelの音色とミックスを変える。標準音源と明示割り当てを点検する。[Bandの演奏](../development/reconstruction-gui-band-playback-2026-11-12.md)・[プラグイン音源](../development/plugin-instruments-2026-11-22.md) | `band-editor` `band-track` |
| 6. ウェーブとDLS | 波形を編集して配置し、同じ素材を音域で鳴らす。[DLS・Waveの統合](../development/reconstruction-r7-s3-2026-11-12.md)・[Wave時刻欄](../development/reconstruction-gui-wave-time-s3-2026-11-12.md) | `wave-editor` `wave-track` `dls-designer` |
| 7. パターン・スタイル・モチーフ | 伴奏候補を作り、Variation、グルーヴ、再現可能な生成を試す。[埋め込みPattern](../development/reconstruction-gui-embedded-pattern-2026-11-12.md)・[スタイルの統合](../development/reconstruction-r7-s4-2026-11-12.md) | `pattern-track` `pattern-track-properties` `pattern-variations` `style-designer` `pattern-editor` `motifs` `style-track` |
| 8. 和声とコード進行 | 相対音符が和声に追従する条件と、SignPostを経由した生成を試す。[Compose Chords](../development/reconstruction-gui-compose-chords-2026-11-12.md) | `chord-track` `chordmap-designer` `compose-chords` |
| 9. 再生と切り替え | ループ、予約、Main／Secondary、Trigger、制御セグメントを聴き分ける。[S2](../development/reconstruction-r7-s2-2026-11-12.md)・[AlignとValid Start](../development/reconstruction-segment-align-2026-11-11.md) | `transport` `transport-transitions` `bookmarks` |
| 10. 演奏制御とミックス | Mute、Marker、Lyric、AudioPath、ToolGraph、Parameter Controlを一つずつ加える。[AudioPath](../development/reconstruction-gui-audiopath-designer-2026-11-12.md)・[Parameter Control](../development/reconstruction-gui-parameter-2026-11-12.md) | `segment-cues` `segment-mute` `parameter-control` `audio-path` `toolgraph` |
| 11. コンテナとスクリプト | エイリアスと配送時刻を確認し、メッセージから問題を切り分ける。[Script Designer](../development/reconstruction-gui-script-designer-2026-11-12.md)・[S5](../development/reconstruction-r7-s5-2026-11-12.md) | `container` `script` `message-window` `script-language` `script-playback` `segment-trigger-script` |
| 12. 録音と書き出し | 外部入力、演奏収録、範囲のオフライン書き出し、バッファー別WAVを使い分ける。[MIDI録音](../development/reconstruction-r3-core-midi-2026-11-11.md)・[FileOutput](../development/reconstruction-gui-file-output-2026-11-12.md) | `capture-and-export` `file-output` |
| 13. HALionを使う | 共有ラックの準備、音色切替、CC・専用オートメーション、出力の条件を確認する。[HALion利用ガイド](../guides/halion/README.md) | 追加調査 |
| 14. 共有・互換性・困ったとき | 編集一式、SMF、WAV、対応ランタイムの受け渡しと欠落・無音の診断を行う。[S6](../development/reconstruction-gui-s6-2026-11-12.md) | `delivery` `legacy-compatibility` |
| 付録. 用語と設定の引き方 | 日英対照、用途索引、根拠をまとめる。[日本語UI用語の対応表](../reference/japanese-ui-glossary.md) | 各章を参照 |

## 執筆・確認の順序

| 順序 | 作業 | 完了条件 |
| --- | --- | --- |
| 1 | 収録範囲と用語を決める。新規Projectから作る4小節と、その複製で使う追加例の入力表を作る。 | ヘルプの全IDに掲載先があり、追加機能は現行の実装・記録に結び付く。入力表に拍子、BPM、PChannel、音符と長さを記す。 |
| 2 | 導入・基本制作・保存（1〜5、12章）を先に通す。英語・日本語の画面表記を照合する。 | 初期状態から同梱音源を選んで2パートを入力し、別プロセスの復元、WAVの範囲と音、SMFの再読込を確認する。Ctrl／Commandとパートごとの操作対象も確認する。 |
| 3 | 応用の各章を制作順に執筆する。音源とサンプル、生成伴奏と和声、再生切替、経路とスクリプトを別々の作業コピーで追加する。 | 各例に開始状態、操作、期待結果、失敗時に見る箇所を記す。保存・再起動、演奏中とオフライン出力、無効ケースのどれを確かめたか証拠と対応づける。 |
| 4 | 移行・復旧・HALionの手順を仕上げる。画面が操作順を左右する箇所に図を採取する。 | 欠落するWave・DLS・プラグイン、保存取消しと再試行、別フォルダーの復元をコピーで試す。日本語の現行画面を使い、図には対象版、画面名、確認箇所、代替テキストを添える。画像は権利が明確な現行アプリと自作例を使う。 |
| 5 | MarkdownとPDFを通読して刊行候補を作る。 | 章内・章間リンク、目次、しおり、タグ、和文検索・コピー、表の折り返しとページ送りを確認する。すべてのページ画像を見て欠けを確認する。別のMacで再生成できるよう、必要なツールとコマンドを残す。 |

今回の原稿は全章の初稿まで収録する。今回の調査で確認したのはカタログ、現行ソース、採取済みの受入記録と組版。手順全体の現行Releaseでの新規通し試験と画面図の採取を、刊行前の追試として残す。過去のCore Audio callback、独立WAV照合、マイクでの音響収録、実機MIDIの記録を個別に扱い、今回観測した範囲と混同しない。

### 刊行前に優先する追試

| 優先 | 材料と操作 | 照合点 |
| --- | --- | --- |
| 1 | クリーン設定の日本語Release、ガイドと同じ4小節。GeneralUser GSで開始位置から再生、保存、別起動、48 kHz WAV、SMFの再読込。 | 開始・終端、2パートのノート、出力の尺、再読込時の音色。GUI操作列と出力の解析結果を保存。 |
| 2 | 作業コピーにトーンWave、DLS、外部Style、Primary切替、ToolGraphを順に追加。4/4と6/8、有限ループ、非ゼロ開始位置を対照にする。 | 元素材と個別配置、相対音符と和声、次拍と次小節、再生中と範囲WAVを個別に照合。 |
| 3 | 独立した設定でHALion 7／Sonic 7、入手できる物理MIDI機器、代表的なWindows制作Project。 | 12月8日の検証以降に変わった入口と復旧手順。物理MIDI機器がない場合は仮想Core MIDIの結果のみを記録。Windowsのランタイム検証は互換性表の該当機能だけに記す。 |

検証用のProjectとログはRTL9210B-CGの `scratch/`、確定した証拠はCT2000X8に保管する。公開する自作fixtureには生成時の値と来歴を添える。通常の更新では、該当章、根拠、制限、PDFの対象版を一緒に更新する。[外部ディスクの開発手順](../development/external-storage.md)

## PDFの作成

[生成スクリプト](../../tools/render-producer-guide.mjs)は、MarkdownをMarkedでHTMLに変換し、Remlの印刷設定を参考にした[組版CSS](../guides/producer/print.css)を適用する。PlaywrightとChromiumでA4 PDFに印刷する。本文の目次と相互参照はPDF内の見出し、資料リンクは対象コミットのリポジトリ上のファイルを指す。

リポジトリルートから以下を実行する。Node.js、Marked、Playwright、Chromiumを使う。初回生成ではNode.js 24.22.3、Marked 17.0.5、Playwright 1.62.1、Chrome 158とmacOSの和文フォントを使用した。Codex付属のツールを自動検出する。別の環境では必要に応じて `PRODUCER_GUIDE_NODE_MODULES` にパッケージのディレクトリ、`PRODUCER_GUIDE_CHROMIUM` にChromium実行ファイルを指定できる。

```sh
node tools/render-producer-guide.mjs \
  /Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/producer-guidebook-2026-12-09/guidebook.pdf
```

初回のPDFは、表紙と目次、14章、付録のA4・16ページ。目次の15リンクと章間参照を含む49の内部リンク、見出しのしおり、ページ番号、文書言語と構造タグを確認した。PDFiumで各章の見出しを日本語検索し、Popplerで全ページを画像化して組版を確認した。照合画像と初版PDFはCT2000X8の `archive/2026-12-09/producer-guidebook/` に保管する。
