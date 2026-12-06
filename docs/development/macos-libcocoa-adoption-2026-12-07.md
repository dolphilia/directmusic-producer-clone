# macOS固有APIのlibcocoa移行と固定版の検証

2026年12月7日、macOS 15.8.3（24H241）のarm64環境で、既存6本のmacOSバックエンド、デモ、試験をCバインディングに切り替えた。CocoaとDarwinファイル操作は別の静的ターゲットで配布する。製品ではProducerのファイル、窓、UIの通常経路を使って照合した。 [移行計画](../plans/macos-libcocoa-adoption-plan.md)

## 固定コミットと取得

各元リポジトリの `codex/macos-libcocoa-adoption` に反映した。Producerの標準構成では `PRODUCER_LOCAL_LIBRARIES_DIR` を空にし、隣接リポジトリから `git archive` で展開する。Releaseと独立接続の展開物は、元のGitツリーに含まれるファイルの内容と実行ビットを照合した。保管済みGit bundleは共通祖先を含む元リポジトリから取得できる。ソースのtarは `PRODUCER_LOCAL_LIBRARIES_DIR` で各ライブラリのディレクトリへ展開して使える。 [現行の取得と固定コミット](../../cmake/ProducerLocalLibraries.cmake) · [ソース照合とアーカイブ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/macos-libcocoa-adoption.LyoJ7d/sources/>)

| 対象 | 確定コミット | 単体・パッケージ試験 |
| --- | --- | --- |
| `libcocoa` | `d2b448fa760eb62725c9110c7fecd11ef35b947a` | 6件。Cデモから非同期Open／Saveを表示し、それぞれ取消し通知を確認 |
| `libatomicwrite` | `af9dfc076be42a050cea11f3661a150091a025e6` | 21件。例の動的依存は `libSystem` |
| `libfileclipboard` | `b791072b4038c67e03d68dd9ac9f3ac6c56c1f8f` | 3件 |
| `libfiledialogbridge` | `22c9e89f3f24ebd07bf4ae58facd2bcc08d01156` | 4件。AppKitの応答を使う独立比較6件をProducer側で実行 |
| `libimebridge` | `6fbd757ac3411a045fdb24ceb6c62c36faf97f9a` | 非GUI3件、Cのみのインストール後試験1件、実窓自己試験 |
| `libuicomponents` | `7a54286b13fd69010e02e709a8a6f508b03edf8b` | 10件。外部AX、キー、マウスの順に適用回数1、2、3を確認 |
| `libwindowhost` | `ee0b17a183c75cfe278f563da7b937df03fb8607` | 3件。同一画面の1×／2×で内容寸法を照合 |

## 受入結果

- 自動試験は作業用コピーと固定版でRelease 160件、独立接続15件。固定版のバンドルに `libcocoa` のMITライセンスを同梱した。保存したバンドルは実行ファイルを直接起動して検証した開発用ビルド。バンドルの厳格な署名検査ではリソース署名に関するエラーが返った。 [Release CTest](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/macos-libcocoa-adoption.LyoJ7d/scratch/libcocoa-adoption.jjD9OW/pinned-release-final-ctest.log>) · [接続CTest](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/macos-libcocoa-adoption.LyoJ7d/scratch/libcocoa-adoption.jjD9OW/pinned-connections-final-ctest.log>) · [アプリ実行ファイルのSHA-256](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/macos-libcocoa-adoption.LyoJ7d/producer-binary-sha256.txt>)
- 固定版でFinder貼り付け5ケースを照合した。SMF取込みは英語・日本語UIでシートの取消し後のフォーカス復帰と再提示からの読込みを確認した。英語UIではAXで対象ファイルの選択とOpenボタンの有効化を確認してから実行した。SMFの新規書き出し、既存ファイル置換の取消し、再試行後の出力バイトも照合した。 [Finderの記録](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/macos-libcocoa-adoption.LyoJ7d/scratch/libcocoa-adoption.jjD9OW/pinned-native.j4KWZI/>) · [SMFの記録](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/macos-libcocoa-adoption.LyoJ7d/scratch/libcocoa-adoption.jjD9OW/pinned-native-rest.poYJbE/>)
- 固定版の浮動Project Treeでは削除の取消し、浮動Propertiesでは文書切替を確認した。Synth Statusでは親窓の最小化・復元、同じ位置への復帰、Core Audio callback再生中の読み出しとReset、移動の取消し、再ドッキング、再起動後の位置復元、閉鎖後のメイン窓へのフォーカス復帰を照合した。 [浮動窓の操作記録](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/macos-libcocoa-adoption.LyoJ7d/scratch/libcocoa-adoption.jjD9OW/pinned-native-rest.poYJbE/>)
- IMEデモは実窓を前面にして自己試験を実行し、絵文字の範囲、前編集・確定・取消し、スクロールと窓移動に伴う候補座標、別窓へ切り替えた後の遅延入力を照合した。標準日本語入力では、上段の `A😀B` の絵文字だけを選択し、「にほん」を入力して取り消した。取消し前の初期画面と取消し後の画像は同じSHA-256だった。再入力して確定すると `AにほんB` が表示され、文書リビジョンと確定回数が一つ増えた。試験後に入力ソースをABCへ戻した。 [実窓の自己試験ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/macos-libcocoa-adoption.LyoJ7d/scratch/libcocoa-adoption.jjD9OW/ime-all-c-activated-self-test.log>) · [標準日本語入力の記録](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/macos-libcocoa-adoption.LyoJ7d/scratch/libcocoa-adoption.jjD9OW/ime-kotoeri.aZFA0A/>)
- 既存6本の実装、デモ、試験でApple APIの操作を `libcocoa` に集約した。追加言語の例外は、`libimebridge` が既存クラスとメタクラスのシンボルを提供する `client_class.m`。AppKitのウィンドウやダイアログの独立比較はProducerの試験に置いた。WindowsとLinuxの実行、およびx86_64での実行は未検証。x86_64では `libcocoa` とDarwinファイル操作のアーカイブをビルドし、アーキテクチャを確認した。 [Darwinファイル実行例の依存](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/macos-libcocoa-adoption.LyoJ7d/sources/atomicwrite-dynamic-dependencies.txt>)
