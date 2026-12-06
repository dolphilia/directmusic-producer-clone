# 既存CライブラリのmacOS固有APIをlibcocoaへ移す計画

調査日 2026年12月7日。`local/integration-libraries/` の各Cライブラリが使うmacOS固有APIを、フレームワークや実装言語にかかわらず `libcocoa` のCバインディングに集約する。先行して既存6本を切り替え、`libuisurface` と `libaccessibilitybridge` は初期実装から同じ境界を使う。各ライブラリは公開API、状態管理、エラーの意味と製品の動作を所有し、実装・デモ・テストは原則 `.c` と `.h` で構成する。ISO Cや標準POSIXなど、対応OS間で同じ契約のAPIを使う共通処理は各ライブラリに置く。 [デスクトップの移行計画](desktop-c-platform-libraries-plan.md)

## 作業用コピーと比較基準

- `local/integration-libraries/libcocoa/` は、元リポジトリの `origin/main` と一致する確定コミット `48070bd4f247448bfcda225aafecb20bd101fb70` を `git archive` で展開した。51ファイルをアーカイブと照合した。既存6本も変更前のProducerが固定していた各コミットから展開した。 [現行の固定コミット](../../cmake/ProducerLocalLibraries.cmake)
- `libuisurface` と `libaccessibilitybridge` は隣接するクローンにコミットもソースファイルもなく、作業用ディレクトリの構成を `local/integration-libraries/` に取り込んだ。初期実装はこのコピーで行い、それぞれ元リポジトリの初回コミットへ反映する。 [初期実装プロンプト](desktop-c-platform-libraries-plan.md#libuisurfaceの初期実装プロンプト)
- 製品の比較基準はJUCE退役後の固定版Releaseとする。`libimebridge` は独立接続とデモで比較し、製品の標準編集欄への採用はカスタム入力欄の導入時に判断する。 [固定版の受入](../development/post-juce-final-acceptance-2026-12-06.md) · [IMEの採用条件](../development/post-juce-ime-input-inventory-2026-12-06.md)

## 置き換える呼び出し

既存6本のうち、AppKitを直接呼ぶ本体は4本、計1,285行。行数は状態管理などを含むmacOS実装ファイル全体を数えている。加えて `libatomicwrite` のDarwin固有のファイル操作と、`libuicomponents` のmacOSデモも移す。

調査対象には、AppKit、Foundation、UniformTypeIdentifiers、CoreFoundation、CoreGraphics、CoreText、Dispatch、Objective-Cランタイムを含める。Darwinのシステムコール、POSIX関数に渡すDarwin専用オプション、Apple固有の型・定数、実装・デモ・試験がSDK呼び出しの代わりに実行するmacOS専用コマンドも対象とする。例えば `fcntl` の共通操作は各ライブラリで利用でき、`F_GETPATH` を使う操作は `libcocoa` に置く。今後使うApplicationServicesのAX、Core Audio、Core MIDIなども同じ基準で判断し、具体的な呼び出しが必要になった段階で対応する。CMakeのOS別ソース選択と、SDKやコンパイラを起動する開発手順は維持する。

| ライブラリ | 移行前のmacOS固有API | libcocoaへの追加と維持する動作 |
| --- | --- | --- |
| `libfileclipboard`（191行） | 一般／名前付きペーストボード、変更番号、型一覧、項目別のファイルURLデータ、メインスレッド確認、FoundationのURL解析とCoreFoundation経由の解放 | ペーストボード、項目とバイト列の取得、型検査、URL解析、オブジェクト解放のC APIを使う。読み取りの順序・重複、変更番号の照合、上限、UTF-8とファイル参照URLの検証はライブラリ側で維持する。 [バックエンド](../../local/integration-libraries/libfileclipboard/src/macos.c) · [Appleの変更番号の仕様](https://developer.apple.com/documentation/appkit/nspasteboard/changecount) |
| `libfiledialogbridge`（335行） | Open／Saveパネルの設定、UTType、非同期シート、結果URL、親窓通知、ネイティブオブジェクトへの関連付け、メインキューへの処理予約 | パネル生成・初期パス設定に加え、UTType、シート完了と取消し、複数結果、閉鎖通知、メインキューのCコールバックを用意する。1親窓1要求、完了1回、破棄後の通知抑止、コールバックからの再開始は要求側が保証する。 [パネル実装](../../local/integration-libraries/libfiledialogbridge/src/macos.c) · [Appleのシート完了仕様](https://developer.apple.com/documentation/appkit/nssavepanel/beginsheetmodal%28for%3Acompletionhandler%3A%29) |
| `libwindowhost`（249行） | NSWindow／NSPanelとボーダーレス窓、親子窓、表示とキー状態、閉鎖デリゲート、通知、論理寸法とバッキング倍率 | 窓・補助窓の生成、プロパティ、親子付け、フォーカス・倍率、閉鎖照会と通知購読を順に追加する。ホスト所有の窓へ接続するときは既存デリゲートを維持する。閉鎖の承認・取消し、子から閉じる順序、親の最小化・復元、借用ハンドルの寿命は窓のCコアで維持する。 [バックエンド](../../local/integration-libraries/libwindowhost/src/macos/macos.c) |
| `libimebridge`（510行） | `NSTextInputClient`、`NSTextInputContext`、イベント、ファーストレスポンダー、文字列・範囲・候補座標 | まずビュー／窓／イベントと座標の共通バインディングを使う。次にCコールバック付き入力クライアントを `libcocoa` に置き、文字範囲・前編集・確定・取消しの処理を従来のIMEコアへ渡す。既存のMac向け入力クライアントと呼び出し元は互換の入口で接続する。 [入力クライアント](../../local/integration-libraries/libimebridge/src/backends/macos/text_input_client.c) · [Mac向け公開ヘッダー](../../local/integration-libraries/libimebridge/include/ime/ime_macos.h) · [Appleの候補座標の仕様](https://developer.apple.com/documentation/appkit/nstextinputclient/firstrect%28forcharacterrange%3Aactualrange%3A%29) |
| `libuicomponents` | macOSのデモ（543行）がビュー・イベント・ネイティブ文字描画・アクセシビリティと、CoreGraphicsの描画コンテキストや図形APIを直接使う | デモをCに移し、窓、入力、クリップ、図形・文字描画、AXの接続にCバインディングを使う。部品の状態管理と描画命令は既存のCコアに置く。 [作業用コピーのmacOSデモ](../../local/integration-libraries/libuicomponents/examples/macos/main.c) |
| `libatomicwrite` | `fcntl(F_GETPATH)`、`fgetattrlist` とボリュームの排他的リネーム対応情報、`renameatx_np(RENAME_EXCL)` | ファイル記述子からのパス取得、排他的リネームの対応照会・実行をDarwin向けのCバインディングにする。`errno`、失敗の分類、上書き禁止、再試行、公開・同期・取消しの順序を維持する。障害注入の入口をCバインディングに合わせる。 [パス取得](../../local/integration-libraries/libatomicwrite/src/atomicwrite_posix.c#L89) · [排他的リネーム](../../local/integration-libraries/libatomicwrite/src/atomicwrite_posix.c#L282) |

## libcocoaの境界と配布

- Cの公開ヘッダーと小さな型付きバインディングを、既存・新規ライブラリの共通の入口とする。Apple SDKの型・定数や所有権は必要に応じて不透明ハンドル、C構造体、Cコールバックで表現する。新規バインディングは使用する機能から追加する。呼び出し元にAppleフレームワークのヘッダーやランタイム操作が必要なくなるところまでを一つの移行単位とする。
- 最初に、型付きの小さなC APIを使える状態を整える。現行の `<libcocoa/libcocoa.h>` はCでは構文確認が通るが、同じObjective-Cファイルで `<AppKit/AppKit.h>` を先に取り込むと、起動方針・ウィンドウスタイルの列挙名が衝突することをClangで確認した。新しい共通型・定数は接頭辞を付け、既存のC利用例との互換を保つ。既存SDK型に触れるコードが混在する箇所は、ヘッダーを両順序で取り込む試験と、必要に応じてCの翻訳単位を分ける方法で進める。Mac専用の公開ヘッダーが受け渡す `NSWindow` や `NSView` の既存型は維持する。 [衝突した宣言](../../local/integration-libraries/libcocoa/include/libcocoa/appkit/application.h#L10)
- `libcocoa` 自身も `.c` と `.h` を第一候補にする。AppleのC APIはCから呼ぶ。Objective-Cのメソッドは、型、呼び出し規約、所有権を保証できる場合に型付きのランタイム呼び出しを使う。ブロックやデリゲート、入力プロトコル、サブクラスなどでコンパイラの言語サポートが必要な場合は、SDKとの接続だけを `libcocoa` の非公開 `.m`／`.mm`／`.swift` に置く。所有権、借用期間、UIスレッド、解除後のコールバックをAPIごとに明記する。借用窓の通知購読は既存デリゲートを上書きしない。構造体の引数・戻り値などの呼び出し規約は、対象アーキテクチャごとに確認する。 [現行の閉鎖コールバック](../../local/integration-libraries/libcocoa/src/appkit/lifecycle.c) · [AppleのObjective-Cランタイム](https://developer.apple.com/documentation/objectivec/objective-c-runtime)
- 利用側で追加言語を使う例外は、既存のObjective-Cクラスのリンク互換に必要な、SDK操作を持たない定義に限定する。互換性の検証には、既存ヘッダーを使うコンパイル・リンクとクラスシンボルの確認を含める。OSの挙動を独立に比較する試験は `libcocoa` の検証かProducerの比較用フィクスチャに置く。例外ごとにファイル、理由、対象ターゲット、互換性または比較動作の検証方法を記録する。
- CMakeはmacOSの構成で `libcocoa` を一度だけ取り込む。Appleフレームワークや追加言語のビルド設定を `libcocoa` に集約し、UI利用側は `libcocoa::libcocoa` へのリンクで必要な依存を受け取る。Darwinのファイル操作は同じリポジトリ内のCターゲットに分け、`libatomicwrite` の単体利用が引き続きUIフレームワークなしで構成できるようにする。単体ビルドとProducerへの `add_subdirectory` で同じターゲット名を使い、配布パッケージはmacOSで `find_dependency(libcocoa CONFIG)` を解決する。インストール先を移した最小Cプロジェクト（`LANGUAGES C`）とC++利用例から構成・リンク・実行を確認する。Windows・Linuxでは従来の構成を使う。 [現行のエクスポート](../../local/integration-libraries/libcocoa/CMakeLists.txt) · [Producerの取得経路](../../cmake/ProducerLocalLibraries.cmake)

## 実装順と段階ごとの受入

1. **依存の入口を作る。** `libcocoa` にサブプロジェクト用ターゲットと固有のオプションを用意し、C／C++ヘッダーとAppKit混在箇所を試験する。最初の新規APIはメインスレッド確認、ペーストボード、必要なFoundation操作に絞る。
2. **ファイル貼り付けを切り替える。** 名前付きペーストボードで順序・重複、日本語と空白、ファイル参照URL、不正データ、更新途中の変更を照合する。その後FinderからProducerのProject Treeへ貼り付け、遅延した結果が新しい選択に混入しないことを確認する。 [前回のFinder受入](../development/post-juce-finder-paste-2026-12-06.md)
3. **Darwinのファイル操作を切り替える。** `libatomicwrite` の排他的公開を、別ファイルとの競合、未対応ボリューム、途中失敗、取消しと再試行で照合する。障害注入を通し、上書き禁止とPOSIX共通部分の既存動作を確認する。
4. **非同期ファイルシートを切り替える。** `libcocoa` 側に最小の非同期Open／Saveデモを用意する。`libfiledialogbridge` で表示前・表示中の取消し、親窓閉鎖、成功・無効結果、同じ窓での再開始を照合する。ProducerのSMF Openと書き出しの既存経路も比較する。 [独立接続の手順](../../apps/library-connection-tests/README.md)
5. **親子窓を切り替える。** まず生成・表示・倍率を移し、その後に閉鎖照会と通知を移す。ライブラリ管理の主窓と借用した既存の親子窓の両方で、親の最小化・復元、子の閉鎖、閉鎖の取消し、フォーカス復帰、同一画面での1×／2×を照合する。製品では浮動Synth Status、Project Tree、Propertiesを比較する。 [浮動窓の受入](../development/post-juce-windowhost-auxiliary-2026-12-06.md)
6. **IMEとデモをCに切り替える。** IMEの共通ビュー／座標操作を先に移し、日本語の未確定・確定・取消し、絵文字を含む選択、候補位置、フォーカス切替・切断後の遅延入力を照合する。`libuicomponents` のデモは窓、入力、CoreGraphicsによる表示と文字描画、AXの順に接続し、マウス、キー、外部AXから同じ操作が一度ずつ届くことを確認する。ライブラリ付属の例・テストもCへ移す。SDKを直接使う独立比較が必要な場合は、`libcocoa` の検証またはProducerの比較用フィクスチャに置く。 [IMEの確認範囲](../development/post-juce-ime-input-inventory-2026-12-06.md)
7. **固定版へ戻す。** 確定コミットを起点にしたコピーとの差分を取り、まず `libcocoa`、次に切り替えた各ライブラリの順で元リポジトリへ反映する。各リポジトリで単体・パッケージ試験を行い、検証済みの変更を `main` へ統合する。GitHubにも反映し、不要な作業ブランチをローカルとGitHubから削除する。Producerは `main` に含まれる確定コミットからクリーンビルドし、同じ接続試験と製品回帰を通す。 [統合とブランチ整理](desktop-c-platform-libraries-plan.md#元リポジトリのmainへ統合する手順)

### 完了条件

- 既存6本の公開ヘッダー、実装、デモ、テスト、CMakeとパッケージ設定を監査する。Apple SDKヘッダー、フレームワークの直接指定、Apple固有の型・関数・定数、ランタイム呼び出し、動的シンボル解決、代替となるmacOS専用コマンドを検索し、該当箇所と依存元を確認する。生成されたターゲットとリンク情報も確認し、Appleフレームワークが必要な場合は `libcocoa` から伝播していること、ファイル専用ターゲットがUIフレームワークを持ち込まないことを照合する。
- `.m`／`.mm`／`.swift` と追加言語設定を棚卸しする。利用側の実装・デモ・試験はCで構成し、残るバイナリ互換用の定義と `libcocoa` 内の接続は、上記の条件と検証を満たしたものに限る。固定版のパッケージをCのみを有効化した別プロジェクトから構成・リンク・実行する。
- 固定版で接続試験と製品回帰を再実行する。実機で確認した挙動、構成・コンパイルまで確認した環境をそれぞれ記録する。ビルド、試験ログ、画面の比較にはリポジトリ指定の外部作業ディスクを使う。 [外部ディスクの作業手順](../development/external-storage.md)

## 作業用コピーでの検証

2026年12月7日。macOS 15.8.3（24H241、arm64）の作業用コピーを使い、製品Releaseの160件と独立接続の15件を確認した。 [ReleaseのCTestログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/libcocoa-adoption.jjD9OW/ime-all-c-producer-ctest.log>) · [接続CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/libcocoa-adoption.jjD9OW/ime-all-c-connections-ctest.log>)

| 対象 | 作業用コピーで確認した結果 |
| --- | --- |
| `libcocoa` | サブプロジェクト用ターゲット、C／C++とAppKitとの両順序のヘッダー取り込み、絵文字のUTF-16範囲、座標からの文字位置、空行のキャレット寸法を含め、arm64で単体CTest 6件。x86_64はビルドと生成物のアーキテクチャを確認。単独のCデモでOpenとSaveの実シートを順に表示し、それぞれの取消し通知を確認した。 [単体CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/libcocoa-adoption.jjD9OW/ime-all-c-cocoa-ctest.log>) · [非同期デモの通知](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/libcocoa-adoption.jjD9OW/upstream-stage.UFzagv/sheet-ax.demo.log>) |
| `libfileclipboard` | 本体と名前付きペーストボードの試験をC化。C化したデモを含む構成でビルドし、単体・パッケージの3件を確認。製品で選択の切替と結果破棄、実Finderの貼り付け5ケースを確認。単一・複数、日本語名、対象外、アプリ内コピーとの切替、Projectルートへの貼り付けを照合した。 [製品操作ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/libcocoa-adoption.jjD9OW/finder.iRXT5e/results.log>) |
| `libatomicwrite` | Darwin固有操作を `libcocoa::darwin_files` へ移した。競合・障害注入・パッケージを含む21件。例の動的依存は `libSystem` のみ。製品で `Meter Boundary.sgp` からSMFを新規書き出し、置換の取消しと確定を確認した。新規と置換後のSHA-256が一致し、モードは `0600`。 [製品操作の照合資料](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/libcocoa-adoption.jjD9OW/native-product.gfC7Nq/libcocoa-atomic-en-notice/>) |
| `libfiledialogbridge` | 本体・デモ・macOS試験をC化。実Open／Saveシートの取消し、破棄、同じ親窓での再開始と、C／C++パッケージの計4件を確認した。成功・無効な選択、フィルター、遅延応答などを検証する既存6件はProducerのAppKit独立比較に移して再実行した。製品では英語・日本語UIでSMF選択の取消し、フォーカス復帰、再提示からの読み込みを照合済み。 [単体CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/libcocoa-adoption.jjD9OW/dialog-c-ctest.log>) · [英語UIの操作記録](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/libcocoa-adoption.jjD9OW/native-product.gfC7Nq/libcocoa-smf-en-explicit-focus/>) · [日本語UIの操作記録](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/libcocoa-adoption.jjD9OW/native-product.gfC7Nq/libcocoa-smf-ja-paste-path/>) |
| `libwindowhost` | 本体・デモ・実窓試験をC化。ライフサイクル・実窓・移設パッケージの3件を確認。同一画面で560 × 320 ptが1×では560 × 320 px、2×では1120 × 640 pxになることを照合し、Cのみのインストール後試験でビューの着脱と子→親の閉鎖を確認した。借用窓の既存デリゲートと遅延通知はProducer側のAppKit独立比較で確認した。製品では浮動Tree、Properties、Synth Statusを操作した。 [1×／2×の実窓](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/libcocoa-adoption.jjD9OW/windowhost-same-display-scales.log>) · [浮動窓の操作ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/libcocoa-adoption.jjD9OW/native-product.gfC7Nq/>) · [Synth Status](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/libcocoa-adoption.jjD9OW/synth-current.S7SedY/candidate/>) |
| `libimebridge` | 本体、デモ、実窓自己試験をC化した。既存クラスのリンク互換用に、SDK操作を持たない `client_class.m` を残し、クラスとメタクラスのシンボルを確認した。非GUI CTest 3件と文書試験のASan／UBSanを確認。試験窓の表示後に対象を前面にすると、実窓自己試験で範囲、スクロール後と窓移動後の候補位置、別窓へ切り替えた後の遅延入力を照合できた。標準日本語入力で「にほん」の前編集と取消し、再入力して一度だけ確定する操作を確認した。 [実窓自己試験](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/libcocoa-adoption.jjD9OW/ime-all-c-activated-self-test.log>) · [日本語入力ログと画面](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/libcocoa-adoption.jjD9OW/ime-kotoeri.aZFA0A/>) |
| `libuicomponents` | macOSデモをC化し、窓、入力、図形、クリップ、文字描画とAXを `libcocoa` に接続した。部品・描画命令などの単体CTest 10件を確認。外部AX、キー、マウスの順に同じApplyへ届け、適用回数が1、2、3と一回ずつ増えた。無効なラジオ項目への実行要求では選択が変わらなかった。 [外部AXと操作の照合ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/libcocoa-adoption.jjD9OW/uicomponents-ax.w8ZAUh/verification.log>) |

Producerの接続試験にAppKitの独立比較7件を加えた。既存6本で追加言語を有効にする箇所は `libimebridge` の互換クラスのビルド設定。Apple SDKを直接使う比較はProducerの試験に置いた。

## 元リポジトリへの反映

各リポジトリの基点からの差分を独立したコピーでビルドし、当初は `codex/macos-libcocoa-adoption` に反映した。Producerの標準構成は確定コミットを隣接するリポジトリから展開する。移設したIMEパッケージは、Cのみを有効にした別プロジェクトで構成・リンクし、入力クライアントの接続と破棄を確認した。 [現行の固定コミット](../../cmake/ProducerLocalLibraries.cmake) · [各ライブラリの単体試験](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/libcocoa-adoption.jjD9OW/upstream-stage.UFzagv/>)

固定版のRelease 160件、独立接続15件を再実行した。C／C++とAppKit混在時のヘッダー取り込み、Darwin専用ターゲットの動的依存、標準構成で展開したソースの内容も照合した。確定コミット、単体試験、実操作とアーカイブの参照先は実装記録にまとめた。 [実装と固定版の検証](../development/macos-libcocoa-adoption-2026-12-07.md)

後続の `libuisurface` では、既存ビューへの着脱、左上原点の論理寸法とバッキング倍率の通知、入力を透過する不透明な子ビューによる部分再描画、CoreGraphicsへのsRGB・乗算済みRGBA8の提示が必要になった。ビューの寿命と再描画を `raster_view.h`、画素の提示を `drawing.h` に追加し、macOS固有の処理を `libcocoa` 内に置いた。 [独立デモと確定コミットの記録](../development/desktop-c-platform-libraries-initial-2026-12-07.md)
