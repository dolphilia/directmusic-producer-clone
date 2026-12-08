# デスクトップのOS依存をCライブラリへ移す計画

Producerの画面と編集操作をC API越しにOSへ接続する。macOSのバックエンドでは `libcocoa` を使い、共通の窓と入力は `libwindowhost`、汎用部品は `libuicomponents`、IMEは `libimebridge` を拡張・利用する。ファイル選択、ファイル貼り付け、単一ファイルの保存には前計画で接続した3本を引き続き使う。新規リポジトリは、CPUで描いた画像をネイティブビューに提示する `libuisurface` と、自前描画の部品をOSの支援技術へ公開する `libaccessibilitybridge` の2本とする。 [既存の接続](../architecture/macos-native-services-and-retained-ui.md) · [OS機能の切り出し計画](macos-native-services-extraction-plan.md)

本計画の初期実装と製品接続に先立ち、既存CライブラリのmacOS固有APIを `libcocoa` のCバインディングへ移す。新規2本のmacOSバックエンド、デモ、テストも `.c` と `.h` で作る。Appleフレームワーク、Darwin固有の操作、Objective-Cランタイムへの直接呼び出しを `libcocoa` に置き、追加言語が必要な接続も同ライブラリ内でC APIに包む。固定版のパッケージはCのみを有効化した利用プロジェクトで確認する。 [先行するlibcocoa移行計画](macos-libcocoa-adoption-plan.md#完了条件)

## libcocoaの導入と元リポジトリへの反映

最初はmacOS用の独立デモで、既存のアプリケーション、窓の内容ビュー、サブビューのC APIを使う。製品では `libwindowhost` や各macOSアダプターが必要とする操作から移す。拡張候補は、ビューの取り外しと部分再描画、座標変換、倍率と表示状態の取得・通知、CoreGraphicsによるピクセル提示やCoreTextによる文字計測。実際に不足した操作を一つずつ追加し、所有権、スレッド、通知解除時点をAPIに明記する。既存のデリゲートがある場面では、Producerの終了確認や `libwindowhost` の閉鎖処理を維持できる接続を選ぶ。 [Producerのアプリケーションデリゲート](../../apps/desktop/src/appearance/AppKitApplication_mac.mm)

1. 最初は `libcocoa` の確定コミット `48070bd4f247448bfcda225aafecb20bd101fb70` を `local/integration-libraries/libcocoa/` へ `git archive` で展開した。先行移行後の固定コミット `d2b448fa760eb62725c9110c7fecd11ef35b947a` を起点に、新規2本を支える追加バインディングを作成した。 [先行移行の確定版](../development/macos-libcocoa-adoption-2026-12-07.md)
2. 統合中は作業用コピーで拡張する。Producerのサブプロジェクトとして使うため、単独インストールと `add_subdirectory` で同じ `libcocoa::libcocoa` ターゲットを参照できるようにし、デモ・テストはライブラリ固有の設定で制御する。macOSバックエンドからリンクし、Producerの共通ヘッダーにはCocoaの型を持ち込まない。
3. `local/integration-libraries/libuisurface/` と `local/integration-libraries/libaccessibilitybridge/` で初期実装とパッケージの利用試験を行い、元リポジトリの初回コミットを以後の統合差分の起点とする。
4. 独立デモとProducerの通常入口で受け入れたら、各元リポジトリの `main` に変更を統合する。Producerの標準構成を `main` に含まれる確定コミットに固定し、固定版から独立接続と製品回帰を再実行する。 [統合とブランチ整理](#元リポジトリのmainへ統合する手順) · [共通CMakeヘルパー](../../cmake/ProducerLocalLibraries.cmake)

## 元リポジトリのmainへ統合する手順

1. ローカルとGitHubの `main` および作業ブランチの先端を確認する。作業用コピーの差分を、最新の `main` を取り込んだ一時ブランチまたはworktreeに反映してコミットする。履歴が分岐している場合は双方の変更を照合し、衝突を解消した統合候補を作る。
2. 統合候補で単体ビルド、CTest、インストール後のCプロジェクトからの利用を確認する。`main` を早送りできる場合は早送りし、分岐している場合は検証済みのマージ結果を使う。Producerが固定しているコミットと削除予定ブランチの先端を、統合後の `main` からたどれることを確認する。
3. GitHub Desktopで `Fetch origin`、ブランチ一覧と履歴の確認、`Push origin` を行い、ローカルとGitHubの `main` が同じコミットを指すことを確認する。不要になった統合済みブランチをローカルとGitHubの両方から削除する。リモートのブランチはGitHub Desktopのブランチ一覧で `origin/` の対象を右クリックし、`Delete Remote Branch` ダイアログで対象を確認して削除する。削除の直前に対象の先端を再確認し、未統合の変更が加わっていればそのブランチの統合をやり直す。完了時は双方のブランチ一覧が `main` のみになったことを確認する。
4. Producerでは、採用した `main` 上のコミットを固定して接続試験と製品回帰を再実行する。コピーの起点と確定コミットを記録する。

## libuisurface

リポジトリ名は **`libuisurface`**、ヘッダーは `uisurface/uisurface.h`、CMakeターゲットは `uisurface::uisurface`。呼び出し元が描画した画像を、既存の窓・ビューの内容領域に提示する。`libwindowhost` が窓の寿命、入力、論理寸法と倍率を管理し、`libuisurface` がピクセル、無効領域、描画先への接続を管理する。現行TimelineはReskiaでsRGBの乗算済みRGBAを作り、CoreGraphicsに渡す前に描画領域の画像を作り直している。この経路を最初の比較に使う。 [Reskiaのピクセル形式](../../apps/desktop/src/sequence/SequenceRaster.cpp#L283) · [現行の画面提示](../../apps/desktop/src/sequence/SequenceView_mac.mm#L51)

| 機能 | 初版 | 製品接続以降 |
| --- | --- | --- |
| ピクセル形式と所有権 | 上から下へ格納するsRGB・乗算済みRGBA8の1形式。行ストライドと提供バイト数を検証し、更新領域をライブラリのバッファにコピーする | Timeline実測で転送が支配的なら、呼び出し元のバッファを直接使う経路を検討 |
| 論理座標とピクセル | 左上原点。ホストから論理寸法と倍率を受け取り、左上を切り下げ、右下を切り上げてから描画範囲にクリップする | 実測のバックバッファ寸法を各OSで照合。1.25×はメモリー描画先とWayland、Win32は指定VMの96 DPIで確認 |
| 部分更新・再表示 | 全面・矩形の更新。重なる無効領域をまとめ、露出時は保持済みの画像から再表示する | スクロール領域とオーバーレイの重なり、複数の離れた更新矩形の性能を検証 |
| 接続と寿命 | 既存ビューに取り付け、取り外し、再接続。リサイズ・倍率変更で旧画像を失効させ、新しい寸法と倍率に対応する画像を受け取る | 補助窓やオーバーレイごとの接続、生存期間と再描画の順序を確認 |
| バックエンド | OSに依存しないメモリー描画先と、`libcocoa` のC APIを使うmacOSの画面提示。デモのアプリ・窓・ビューも同じAPIを使う | Win32の `WM_PAINT` と部分無効化で同じ契約を検証し、その後Waylandを検証 |
| 画面提示の計測 | 既知の画像で出力を照合し、更新領域と再表示回数を確認できるデモ | Timelineでスクロール時の描画開始、提示までの時間、欠落、コピー量を現行と比較。GPU提示は測定後に判断 |

フォント選択・文字計測は描画側で扱う。ビュー内の重ね順とヒット判定はホスト・UI側が管理し、描画とアクセシビリティの矩形には同じレイアウトを使う。最初のデモは同一画面の1×／2×と、メモリー描画先での1.25×を照合する。 [レイアウトと座標の既存方針](macos-retained-ui-design-notes.md#レイアウトとフレームの確定) · [Win32の部分無効化](https://learn.microsoft.com/en-us/windows/win32/gdi/invalidating-and-validating-the-update-region) · [Timelineの比較記録](../development/post-juce-final-acceptance-2026-12-06.md#再生中のtimeline)

## libaccessibilitybridge

リポジトリ名は **`libaccessibilitybridge`**、ヘッダーは `accessibilitybridge/accessibilitybridge.h`、CMakeターゲットは `accessibilitybridge::accessibilitybridge`。自前描画のUIについて、呼び出し元が渡した要素ツリー、状態、操作をOSの支援技術へ公開する。画面の入力はホストが配送し、支援技術からの操作は既存のUIコマンドへ戻す。現行のProject Treeは行の選択と展開、メニュー項目の無効・チェック状態、メニューを閉じた後のフォーカス復帰をAppKitに公開している。 [現行TreeとAXの接続](../architecture/macos-native-services-and-retained-ui.md#配置と操作の共有) · [VoiceOverの照合記録](../development/post-juce-voiceover-pinned-release-2026-12-06.md#project-treeの行メニュー)

| 機能 | 初版 | 製品接続以降 |
| --- | --- | --- |
| 要素ツリー | 接続内で安定したID、ルートと順序付きの親子、UTF-8の名前、役割、論理矩形。ツリー全体を検証してから一括更新する | 大きなTreeや表の差分更新、仮想行、見えている範囲の公開 |
| 役割と状態 | ボタン、チェックボックス、Tree・行、メニュー・項目。無効、選択、チェック、展開、フォーカスを表現する | 表・セル、ラジオ、スライダー、スクロール、テキスト編集と選択範囲 |
| 操作 | 押下、フォーカス、選択、展開・折りたたみ、メニュー表示をコールバックで共通のUIコマンドへ戻す。アプリのキー操作のフォーカスと支援技術で閲覧できる範囲を扱う | 増減、値設定、スクロール、テキスト範囲操作 |
| 変更通知 | フォーカス・選択・状態の変更、子メニューの開閉。安定IDで同じ要素を追跡し、削除・切断後の遅延操作を破棄する | 大量更新の通知集約、実際の支援技術による読み上げ順とフォーカスの回帰 |
| 座標 | ホストのレイアウトから渡る左上原点の論理矩形を使う。OSが必要とする座標変換はバックエンドで行う | クリップ、浮動窓やポップアップを含むヒット判定、スクロール追従 |
| バックエンド | Cコア、記録用バックエンド、AccessKit Cバインディングを使う任意のmacOS接続。デモのホストとライブラリ自身のmacOS固有API呼び出しは `libcocoa` を使う | Win32 UI AutomationとLinux AT-SPIで同じ操作を照合。AccessKitが現行の操作を満たせない箇所は、`libcocoa` に必要な接続を追加するか判断 |

共通コアと公開APIはCで作る。AccessKitは固定版の既存C APIを任意の別ターゲットから使う。採用判断では配布時の依存、別プロセスのAXクライアントでの操作結果、macOS連携を付属C APIと `libcocoa` の呼び出しだけで構成できることを確認する。初版では安定IDを状態更新で維持し、無効項目の閲覧と実行の可否をそれぞれ検証する。 [AccessKitの対応先](https://accesskit.dev/) · [Cバインディングとビルド](https://github.com/AccessKit/accesskit-c) · [UI Automation Provider](https://learn.microsoft.com/en-us/windows/win32/winauto/uiauto-providersoverview) · [AT-SPIの要素モデル](https://gnome.pages.gitlab.gnome.org/at-spi2-core/devel-docs/doc-org.a11y.atspi.Accessible.html)

## libuisurfaceの初期実装プロンプト

```text
Producerの local/integration-libraries/libuisurface/ で、Cライブラリ libuisurface の初期実装を作成してください。呼び出し元がCPUで描いた画像を既存のネイティブビューへ提示する、Producerから独立したライブラリです。公開APIと共通コアはC17、ビルドはCMake 3.24以上とし、ヘッダー uisurface/uisurface.h と静的ターゲット uisurface::uisurface を公開してください。バックエンド、デモ、テストを .c と .h で構成し、公開ヘッダーはCとC++から使えるようにしてください。

1. 不透明ハンドルで描画先を管理してください。ホストから論理寸法と倍率を受け取り、左上原点の論理矩形を端数倍率でも正しく物理ピクセルへ変換・クリップしてください。画素は上から下へ並ぶsRGB・乗算済みRGBA8です。全面更新、矩形更新、保持画像の再表示を実装してください。入力は関数内でコピーし、呼び出し後は呼び出し元が解放・再利用できます。行ストライド、提供バイト数、境界、整数オーバーフローを検証し、不正な更新で表示中の内容が壊れないようにしてください。
2. 同じAPIを使うメモリー描画先と、既存のネイティブビューの下に接続できるmacOS描画先を作ってください。macOS専用のCヘッダーで接続を提供してください。ビューの接続、無効領域、描画コンテキスト、CoreGraphicsでの画像提示、デモのアプリ起動と窓の取得を含め、macOS固有APIは libcocoa のCバインディングを利用してください。不足するバインディングは使用箇所と契約を先行計画へ戻し、連携する libcocoa の版を記録してください。
3. ホストと描画先の所有権、UIスレッド制約、取り外しと窓の破棄の順を文書化してください。リサイズ・倍率変更後に旧画像を失効させ、新しい寸法と倍率で再描画できる契約にしてください。初版のネイティブ提示は通常の不透明なホストを対象とし、デモは背景色を明示してください。画素の乗算済みアルファはメモリー描画先でも照合してください。レンダラーは呼び出し側から差し替えられる構成にしてください。
4. CTestでは、1×／1.25×／2×、四隅と端のクリップ、行末に余白のある入力、重なる更新、ストライド・長さの不正、保持画像の再表示、リサイズと再接続を確認してください。ネイティブデモでは小さな領域を更新して周囲の画素が保たれ、リサイズ・再表示・閉鎖が成立することを確認してください。共通コアがmacOSの依存なしで構成できるようにしてください。Win32の GDI／WM_PAINT は初版の次に同じ契約を試す対象です。
5. READMEにAPIの契約、サンプルの起動手順、依存の固定版、OSごとの実装・実行結果を記録してください。インストール後に CMake の LANGUAGES C だけを有効にした別プロジェクトから find_package で構成・リンク・実行してください。ソース、CMake、パッケージ設定を確認し、Apple SDKの直接参照と追加言語設定が利用側に残っていないことも記録してください。元リポジトリへの初回反映に使う作業用ソースと試験結果を記録してください。
```

## libaccessibilitybridgeの初期実装プロンプト

```text
Producerの local/integration-libraries/libaccessibilitybridge/ で、Cライブラリ libaccessibilitybridge の初期実装を作成してください。アプリが自前描画する部品の構造、状態、操作をOSの支援技術へ公開します。公開APIと共通コアはC17、ビルドはCMake 3.24以上とし、ヘッダー accessibilitybridge/accessibilitybridge.h と静的ターゲット accessibilitybridge::accessibilitybridge を公開してください。コアはProducer、特定のウィジェット、描画ライブラリ、OS SDKに依存しない構成にしてください。バックエンド、デモ、テストを .c と .h で構成し、公開ヘッダーはCとC++から使えるようにしてください。

1. 接続内で再利用しない安定ID、ルートと順序付きの親子、UTF-8名、役割、状態、左上原点のウィンドウ内論理矩形を含むツリーを受け付けてください。ルート、参照、循環、重複ID、フォーカス先を検証し、全体を受け入れた場合だけ置き換えてください。入力データは取り込み時に所有権を確定し、呼び出し元の一時メモリーを保持しないようにしてください。初版の役割はボタン、チェックボックス、Tree・行、メニュー・項目です。
2. 押下、フォーカス、選択、展開・折りたたみ、メニュー表示の要求を、アプリが登録したコールバックへ渡してください。操作時に現在のIDと状態を照合し、削除・切断済みの要素への要求と、無効な項目の実行を拒否してください。無効な項目も読み取りや支援技術での閲覧カーソルの移動の対象に含めてください。状態更新で生存しているIDを追跡し、子メニューを閉じたら起点へフォーカスを戻すようデモを作ってください。ネイティブコールバックとUIスレッドの受け渡し、切断時の寿命を文書化してください。
3. 記録用バックエンドに加え、固定版の AccessKit Cバインディングを任意のmacOSバックエンドとして接続してください。デモの窓とビュー、座標変換、アクセシビリティ操作を含め、自前実装で呼ぶmacOS固有APIは libcocoa のCバインディングを利用してください。AccessKitは付属のC APIから使います。AccessKitで必要な操作が再現できない場合は、再現手順と必要な libcocoa のバインディングを記録し、共通コアとデモを検証できる状態にしてください。Win32 UI AutomationとLinux AT-SPIは初版の次に同じ操作を試す対象です。
4. CTestで不正ツリー、変更後も維持されるID、同じ要素への状態通知、無効項目、削除・閉鎖後の遅延操作を確認してください。macOSのログインセッションでは外部AXクライアントでTree、メニュー、押下後の状態を取得し、VoiceOverで無効項目、子メニュー、Esc後のフォーカス復帰を照合してください。記録用バックエンド、外部AXクライアント、VoiceOverの結果はそれぞれ記録してください。
5. READMEにAPIと通知・スレッドの契約、依存の固定版とライセンス、利用例、OSごとの実装・実行結果を記載してください。外部依存を無効にした共通コアを構成・検証し、インストール後に CMake の LANGUAGES C だけを有効にした別プロジェクトから find_package で構成・リンク・実行してください。ソース、CMake、パッケージ設定を確認し、Apple SDKの直接参照と追加言語設定が利用側に残っていないことも記録してください。元リポジトリへの初回反映に使う作業用ソースと試験結果を記録してください。
```

## Producerでの最初の受入

1. `libcocoa` の作業用コピーと `libwindowhost` を使い、親窓と浮動パネルの独立デモで、最小化・復元、閉鎖と再表示、フォーカス復帰を照合する。
2. 作業用コピーで作った初期版の2本を、浮動Project Treeを模した同じデモに接続する。部分更新と倍率、無効項目・チェック済み項目・子メニュー、閉じた後のフォーカスを同じ画面で確認する。macOSで現行操作と比較し、Win32で窓・提示・アクセシビリティの共通契約を確認してからAPIを安定版へ進める。
3. Producerでは `libuisurface` をTimelineの部分提示、`libaccessibilitybridge` をProject Treeの行メニューにそれぞれ接続し、独立デモの結果と製品の回帰を照合する。受入の済んだ拡張を元リポジトリへ反映し、固定コミットに切り替える。 [既存のRelease比較条件](../development/post-juce-final-acceptance-2026-12-06.md)

## 初期実装の結果

2026年12月7日。2本とも共通コア、macOSアダプター、独立デモ、テストをCで実装した。共通コアの単独構成と、macOS接続を有効にした構成をそれぞれインストールし、移設後にCのみのプロジェクトから利用できることを確認した。描画先の着脱、1×／2×の実窓での部分更新と再表示、外部AXでの無効状態・チェック変更・子メニュー・Esc後のフォーカス復帰を照合した。VoiceOverは稼働時の子メニュー認識とEsc後の復帰を確認し、VoiceOver単独での無効項目への移動と子メニューを開く操作を継続課題とした。 [確定コミット、再現手順と検証結果](../development/desktop-c-platform-libraries-initial-2026-12-07.md)

作業用コピー9本の元リポジトリを照合し、作業ブランチが残っていた `libimebridge` と `libuicomponents` を `main` に早送りで統合した。統合済みの3ブランチをローカルとGitHubから削除した。 [ブランチ整理の検証記録](../development/desktop-c-platform-libraries-initial-2026-12-07.md#元リポジトリのmainへの一本化)

GitHub Desktopで9本の `origin` を取得してブランチ一覧を照合した。全リポジトリで `main` が唯一のブランチで、ローカルとリモート追跡の先端は一致した。

## 浮動パネルの独立接続

2026年12月7日。macOSの独立デモに親窓と浮動Project Treeを追加し、`libwindowhost`、`libuisurface`、`libaccessibilitybridge` を接続した。同一画面の1×／2×、部分更新と保持画素からの再表示、親窓の最小化・復元、浮動窓の閉鎖・再表示、外部AXからのチェック・無効項目・子メニュー・Esc後の復帰を確認した。固定版の独立接続16件とProducer Release 160件が通過した。 [独立接続の記録](../development/desktop-platform-panel-connection-2026-12-07.md)

Win32の独立デモは同じCの画面モデルを使い、所有窓、GDI、UI Automationを接続した。x64向け実行ファイルと移設したUI AutomationパッケージをCのみの利用側からリンクした。以後のWindows 11検証にはUTMの `packer-vm-1735447014` を使う。同VMのWindows 11ビルド26100.1742で、ARM64とx64エミュレーションのGDI・所有窓を確認し、x64で外部UI Automationと独立デモも検証した。 [Win32独立デモの記録](../development/desktop-platform-panel-connection-2026-12-07.md#win32の独立デモとui-automationの追加)

固定版の外部UI Automationと独立デモを、同VMでARM64ネイティブとx64エミュレーションの両方から再検証した。96 DPIでは部分無効化、クライアント領域と描画バッファの実寸、リサイズ後の更新、TreeItem・無効状態・チェック変更を照合した。Windowsの受入には指定VMで確認した96 DPIを用いる。VMに追加設定が必要なカスタム倍率の実行試験は、ユーザーの指定により今回の範囲から外した。 [ARM64と描画寸法の検証記録](../development/desktop-platform-panel-connection-2026-12-07.md#arm64ネイティブのui-automationと描画寸法)

横・縦Timelineの提示とProject Treeの行メニューにCライブラリを接続した。Producer Release 160件、接続前後の横Timelineの画素、描画先作成失敗からの復旧、横・縦の実操作を確認した。英語2×の横Timelineを同一Releaseで比較し、152回のスクロールとズームで提示を確認した。終了時の画面は一致し、更新要求から提示完了までの中央値は1 ms未満の増加だった。製品のVoiceOverで子メニューから並べ替えし、元のProject行への復帰を確認した。読み上げ文言、修正後の製品と独立デモでのVoiceOverの確認を継続する。 [製品接続の記録](../development/desktop-platform-panel-connection-2026-12-07.md#producerのtimelineとproject-tree)

## LinuxのWaylandとAT-SPI

WaylandとAT-SPIのCバックエンドを作業用コピーに追加した。Debian x86_64で、Westonによる1.25×の部分提示と、別プロセスのAT-SPIから無効項目、チェック更新、子メニュー、フォーカス復帰を照合した。AccessKit CはLinuxのみ不具合修正を含む0.23.2を固定した。両パッケージの移設後にCのみの利用とASan／UBSanを確認した。 [Linuxの検証記録](../development/desktop-platform-linux-2026-12-07.md)

## 固定版での再検証

`libwindowhost`、`libuisurface`、`libaccessibilitybridge` の検証済み拡張をそれぞれ `main` に統合し、GitHub Desktopで公開した。ローカルの統合済み一時ブランチを削除し、GitHubとローカルの `main` が同じコミットを指すことを確認した。Producerの固定コミットを更新し、標準構成でReleaseのCTest 160件とmacOS独立接続のCTest 16件が通過した。 [固定コミットと再検証の記録](../development/desktop-platform-panel-connection-2026-12-07.md#検証済みのcライブラリのmainへの反映)

macOSのAccessKit接続に、`libcocoa` 経由の親子メニューの開閉と項目選択通知を追加した。外部AXで開閉順、無効状態、チェック変更、Esc後の2段階のフォーカス復帰を照合した。2本をGitHub Desktopから公開して `main` に一本化し、固定版でProducer Release 160件と独立接続16件が再通過した。VoiceOver専用キーによる操作と読み上げ、AccessKitが行に公開していない `AXShowMenu` と開閉操作のCバインディング比較を継続する。 [macOSの親子メニュー通知](../development/desktop-platform-panel-connection-2026-12-07.md#macosの親子メニュー通知)

`libcocoa` のネイティブツリー接続を追加し、独立デモで行の `AXShowMenu` と書き込み可能な `AXDisclosing` を公開した。外部AXで行の開閉、再表示時の子行の同一性、親子メニュー、無効項目、チェックマーク、Esc後のフォーカスを確認した。AccessKit接続は比較用に残した。2本をGitHub Desktopから公開して `main` に一本化し、固定版のRelease 160件と独立接続17件が通過した。VoiceOver稼働中の外部AXを照合し、VoiceOver専用キーによる操作と読み上げ文言は継続確認とした。 [macOSの行メニューと開閉操作](../development/desktop-platform-panel-connection-2026-12-07.md#macosの行メニューと開閉操作)

横Timelineで離れた再生線の更新と、スクロールが重なる更新を測定した。2本だけを描き直す試作では再生線のみのコピー量が約半分になった。スクロール直前の保持画像で203画素の差を確認したため、外接矩形の描画を採用し、途中と終了時の画素を照合する計測手順を追加した。 [測定結果と画素差](../development/desktop-platform-panel-connection-2026-12-07.md#timelineの離れた再生線の更新)

macOSの浮動パネル試験を、署名済みの一時コピーをLaunchServicesで起動する手順に変更した。ネイティブツリーとAccessKitの両方で浮動パネルのフォーカス復帰を再確認し、固定版の独立接続CTest 17件が通過した。 [起動とフォーカスの検証](../development/desktop-platform-panel-connection-2026-12-07.md#macos浮動パネル試験の起動とフォーカス)

別プロセスのCのAXクライアントを追加し、行を閉じて開いた後の子要素の同一性、無効項目とチェック状態、閉鎖済み項目への遅延操作、子メニューの選択後に同じ行へフォーカスが戻ることを固定版で確認した。 [外部AXの検証](../development/desktop-platform-panel-connection-2026-12-07.md#macosの行メニューと開閉操作)

Timelineの保持画像更新とCore Graphicsへの提示処理を別々に計測した。英語2×で集計した138フレームでは、2回のコピーにかかる時間の上限は描画コールバックの最大40.2％だった。この結果に基づき、CPUの保持画像を使う現行経路を採用する。計測追加前と画素が一致し、固定版ReleaseのCTest 160件が通過した。 [画素転送の時間と採用判断](../development/desktop-platform-panel-connection-2026-12-07.md#timelineの画素転送の時間)

同じ固定Releaseの製品Project Treeで、子メニューからのサイズ順変更と、実行後およびEscで閉じた後のProject行へのフォーカス復帰を通常のキーボード操作で再確認した。 [固定ReleaseのProject Treeのキー操作](../development/desktop-platform-panel-connection-2026-12-07.md#固定releaseのproject-treeのキー操作)

Project Treeと同じ保持型ポップアップで79行を表示し、スクロール矢印に重なる行のAX矩形を、その行をクリックできる範囲に合わせた。上下端と途中のクリップ、スクロール後のAXヒット判定、見えなくなった行への遅延押下の拒否、末尾選択時のAXフォーカスの追従を確認した。修正前後で表示画素は一致し、固定ReleaseのCTest 160件が通過した。VoiceOver専用キーと読み上げは引き続き確認する。 [スクロールする行メニューの検証](../development/desktop-platform-panel-connection-2026-12-07.md#スクロールする行メニューの公開範囲)

独立デモの共有Cモデルに子メニューの展開・折りたたみ操作を追加した。指定Windows 11 VMのARM64とx64エミュレーションで、外部UI Automationから親子メニュー、無効項目、チェック変更、閉鎖後の遅延操作、Esc後の2段階のフォーカス復帰を確認した。macOSのネイティブツリーでも展開と折りたたみを照合し、独立接続CTest 17件が通過した。 [外部UI Automationの親子メニュー検証](../development/desktop-platform-panel-connection-2026-12-07.md#windowsの外部ui-automationからの親子メニュー操作)

2026年12月8日、`libcocoa` の固定コミットと作業用コピーを上流 `main` の `6f229f1` に更新した。他の8本は固定版と上流の差分を照合し、現在の固定コミットを継続する。 [更新と検証の記録](../development/desktop-libcocoa-refresh-2026-12-08.md)

## 初版と製品接続の受入結果

2026年12月9日。macOSの固定版でVoiceOverの確認を終えた。独立デモでは専用キーで行メニューと子メニューを開き、無効項目の閲覧と実行拒否、チェックの字幕、Escごとのフォーカス復帰を確認した。Producerでは行メニューの起動、無効項目と並べ替えの字幕、Project行への復帰を照合した。 [VoiceOverの検証記録](../development/desktop-platform-voiceover-2026-12-09.md)

長い行メニューの上下スクロール矢印をAXに公開した。79項目の試験でVoiceOverによる矢印の押下、ポインター追従が末尾まで進んだときのフォーカス、Esc後の復帰を確認した。固定版のProducer Release 166件とmacOS独立接続17件が通過した。 [長いメニューの実行と画素照合](../development/desktop-platform-voiceover-2026-12-09.md#長いメニューのaxスクロール)

独立Cパッケージ、macOSの製品接続、指定Windows 11 VMの96 DPIでのGDI・UI Automation、Linuxの1.25× Wayland・外部AT-SPI、元リポジトリの `main` への統合と固定版の再検証を受け入れた。機能表の追加役割と大きな表の差分更新は、利用する画面を接続する際の拡張項目として引き継ぐ。 [初期実装](../development/desktop-c-platform-libraries-initial-2026-12-07.md) · [macOSとWindowsの接続](../development/desktop-platform-panel-connection-2026-12-07.md) · [Linuxの接続](../development/desktop-platform-linux-2026-12-07.md)
