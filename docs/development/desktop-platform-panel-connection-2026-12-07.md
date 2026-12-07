# 浮動Project TreeのデスクトップCライブラリ接続

2026年12月7日。macOS 15.8.3（24H241、arm64）で、Cの独立デモに `libwindowhost` の親窓と浮動パネルを接続した。行・メニューの状態と論理矩形を描画、ヒット判定、AXで共用する。背景と行の画素は `libuisurface` が保持し、透明なキャンバスが文字、キー入力、ポインタ入力と `libaccessibilitybridge` のネイティブ接続を担当する。AccessKitは0.23.0を使用した。 [試験の起動手順](../../apps/library-connection-tests/README.md#浮動project-tree)

## macOSの確認

| 項目 | 結果 |
| --- | --- |
| 親窓と浮動窓 | 親窓を実際に最小化すると浮動窓が隠れ、復元すると元の親に接続し直して表示された。浮動窓を閉じると親窓にフォーカスが戻り、開き直すとTreeの行にフォーカスが入った。親窓の閉鎖では子窓が先に閉じた。 |
| 画素と倍率 | 32 × 16 ptの色見本を更新した。同一画面の1×では32 × 16 px、2×では64 × 32 pxだけが変わり、周囲の保持画素は変化しなかった。ネイティブ提示の矩形も一致した。再表示では保持画素を全面提示し、リサイズでは世代とAXのルート矩形が変わった。 |
| 外部AX | AXOutline、行、無効項目、チェック状態の変更、Sortの子メニューを取得した。Escで子→親項目→元の行に戻った。閉じたメニュー項目への遅延操作は無効だった。 |
| 固定版 | `libcocoa` の独立CTest 6件、コミットから展開した接続CTest 16件、Producer ReleaseのCTest 160件が通過した。 |

透明キャンバス、追従配置、最小化・復元の追加C APIを `libcocoa` の `main`（`ef7ab50943fbcc0ff97243904cd6ffa509a069b8`）に統合し、GitHub Desktopで公開した。CMakeの固定コミットはこの版へ更新した。この段階の独立デモでは `libuisurface` と `libaccessibilitybridge` の初回コミットを使った。 [CMakeの固定版](../../cmake/ProducerLocalLibraries.cmake) · [比較画像と検証ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-platform-panel-connection/>)

VoiceOver単独での無効項目・子メニューの操作と、ProducerのTimelineとProject Treeへの接続は継続する。 [先行のVoiceOver照合](desktop-c-platform-libraries-initial-2026-12-07.md#確認結果) · [製品受入の順序](../plans/desktop-c-platform-libraries-plan.md#producerでの最初の受入)

## Win32の作業用コピー

`libuisurface` にTop-down DIBで矩形を提示するCバックエンドを追加した。部分更新と再表示は `WM_PAINT`、所定の範囲の描画は `WM_PRINTCLIENT` でも試験する。`libwindowhost` は共通の状態機械にWin32の親窓と所有パネルを接続し、開閉、最小化・復元、DPIと寸法を通知する。どちらも作業用コピーで、既存macOS版の入口も維持する。

ハッシュを照合したLLVM-MinGW 20261202で、両ライブラリと試験をx64／ARM64向けに構成・コンパイル・リンクした。ARM64では移設したGDIパッケージをCのみの別プロジェクトからリンクした。CrossOver 26.3.0ではメモリー描画の試験が通過し、ネイティブ側は `COMCTL32.GetWindowSubclass` の未実装で停止した。 [LLVM-MinGW配布物](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261202) · [ビルドと互換環境のログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-platform-panel-connection/>)

既存のWindows 11 ARM64検証VMを外部ディスクにコピーし、UTMで `Desktop C Platform Windows 11` を起動した。試験用コピーはサインイン画面にあり、ゲストエージェントは応答しなかった。ARM64の試験実行ファイルを読み取り専用ISOにまとめた。サインイン後にWindows上で窓とGDIを照合し、UI Automationを同じデモへ接続する。 [試験ISO](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/desktop-win32-probe.yWDawI/desktop-win32-tests.iso>)

## Win32の独立デモとUI Automationの追加

macOSとWin32の独立デモで、行・メニュー・キーボード操作、論理矩形、部分更新を同じCのモデルから使う。Win32版は所有窓を `libwindowhost`、GDIによる提示を `libuisurface`、`WM_GETOBJECT` と外部UI Automationを `libaccessibilitybridge` に接続する。Windowsのアダプターでは対象ウィンドウのDPIから矩形を変換し、外部からの操作をUIスレッドに配送する時点でIDと状態を再検証する。

LLVM-MinGWでWindows x64のデモと外部UI Automationの試験をビルドした。UI Automationのインストール先を移設し、Cのみの別プロジェクトからもリンクした。共有モデルへの変更後に、macOSの独立接続CTest 16件が通過した。 [独立デモの構成](../../apps/library-connection-tests/README.md#浮動project-tree)

CrossOver 26.3.0の再試験では、GDIの1×で16 × 12 pxの更新、保持画素の再表示、リサイズ・着脱と、所有窓の最小化・復元、閉鎖の取消し、子窓を先に閉じる順序が通過した。LLVM-MinGWの `libunwind.dll` 依存を静的リンクで解消した後は、同じ互換環境で独立デモの32 × 16 px更新、メニューの内部状態、所有窓の試験が通過した。外部UI Automationは試験クライアントの `CreatePropertyCondition` 呼び出しで停止した。 [互換環境のログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-platform-producer-connection.4GnxIL/desktop-ui-automation-static-crossover.log>)

初回の読み取り専用ISOにARM64とx64の窓・GDI試験、x64のUI Automation試験と独立デモを収めた。準備時にUTMの `Desktop C Platform Windows 11` でロック画面まで確認した。ISOのSHA-256は `5e692b765b47941dd8ed3f1d53aa994e86758f94c45c3d17dde7d965356fbd91`。 [初回の試験ISO](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/desktop-win32-probe.yWDawI/desktop-win32-uia-static-tests.iso>)

指定されたUTM VM `packer-vm-1735447014` のWindows 11 ARM64（ビルド26100.1742）で、SHA-256を照合したZIPを展開し、`RunTests.cmd` を実行した。初回はUI Automationの試験コールバックがフォーカス要求を受けて終了した。試験モデルでフォーカスの更新も処理するように修正し、押下が1回だけ届いてチェックが変わることを再試験した。再試験の終了コードは0だった。 [試験ログと再現用ZIP](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/windows-11-desktop-c-platform.R9KelT/>)

ARM64ネイティブとx64エミュレーションの双方で、96 DPIの16 × 12 px部分更新、`WM_PAINT`、保持画素の再表示、合成、リサイズ・着脱と、所有窓の最小化・復元、閉鎖取消し、子窓を先に閉じる順序を確認した。x64では別プロセスからTreeItem、無効状態、矩形、Toggle後のチェックを照合し、統合デモで32 × 16 px部分更新、メニュー状態、所有窓の復元と閉鎖を確認した。 [Windowsの通過ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/windows-11-desktop-c-platform.R9KelT/guest.log>)

### ARM64ネイティブのUI Automationと描画寸法

固定版の3ライブラリからARM64とx64のReleaseをビルドした。ARM64は公式AccessKit C 0.23.0のARM64用静的COFFアーカイブを明示してLLVM-MinGWでリンクした。指定の `packer-vm-1735447014`（Windows 11ビルド26100.1742）で、SHA-256を照合したZIPを実行した。ARM64ネイティブとx64エミュレーションの両方で、別プロセスのUI AutomationからTreeItem、無効状態、96 DPIでの矩形、Toggleによるチェック変更を確認した。各アーキテクチャでGDI、所有窓、2本の共通コア試験、独立デモも通過し、バッチの終了コードは0だった。 [ゲストログと再現用ZIP](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/windows-display-metrics.l4hnbf/>)

独立デモの自己試験で、Win32のクライアント領域と `libwindowhost`・`libuisurface` の報告する倍率と物理寸法を照合した。両アーキテクチャで、32 × 16 pxの部分無効化と、リサイズ前後の420 × 296 pxおよび444 × 304 pxの一致を確認した。今回のゲストではMicrosoft Basic Display Driverが800 × 600の1モードだけを公開し、通常の倍率・解像度プルダウンが無効だった。Windowsの受入は実行済みの96 DPIを対象とし、カスタム倍率の実行試験はユーザーの指定により省略する。 [自己試験の実装](../../apps/library-connection-tests/desktop_panel_win32.c) · [ゲストの表示設定](https://support.microsoft.com/en-gb/windows/hardware/display-graphics/change-your-screen-resolution-and-layout-in-windows)

## ProducerのTimelineとProject Tree

Producerの横・縦Timelineの描画領域を `libuisurface` の保持バッファに接続した。Reskiaの更新矩形をピクセルに変換してバッファへコピーし、提示は `libcocoa` から行う。リサイズ時は新しい全面を同期する。Project Treeの行メニューと子メニューは `libaccessibilitybridge` に名前・矩形・選択・チェック・無効状態を公開し、AXからの実行要求を同じツリーで検証する。macOSへの公開は既存のAppKitメニュー要素と通知を使う。 [Timelineの接続](../../apps/desktop/src/sequence/SequenceView_mac.mm) · [行メニューの接続](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

固定コミットから構成したProducer ReleaseのCTest 160件が通過した。英語2×で `Vertical Integration.pro` を開き、接続前と接続後で横Timelineおよびウィンドウ全体のPNGがバイト一致した。初回の描画先作成失敗を注入すると、代替表示の後に復旧し、同じPNGを出力した。別の `Windows Focus Baseline.pro` では横・縦の切り替え、再生・停止とスクロールを操作した。横Timelineの再生線では、1回あたり17,376〜34,752バイトを保持バッファへコピーする更新を234件記録した。縦Timelineはこの操作で全面更新となった。Core Audioコールバックのレンダリング期限超過は0件だった。 [Releaseログ・画像・描画計測](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-platform-producer-connection.4GnxIL/>)

横Timelineの比較では、同じReleaseバイナリで提示経路を切り替え、従来、Cライブラリ、Cライブラリ、従来の順に2回ずつ実行した。英語2×で `Vertical Integration.pro` を開き、時間倍率0.75から `--timeline-presentation-probe` が既存の横スクロール処理を24回、ズーム処理を14回呼んだ。152操作すべてに対応する提示を検出し、終了時の4枚のウィンドウPNGと試験前後の入力ハッシュは一致した。計測範囲は最初の再描画要求から描画関数内のCore Graphicsへの提示完了まで。 [集計・生ログ・再現スクリプト](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/producer-timeline-presentation.7kREKq/>)

| 操作 | 更新要求から提示完了の中央値 | 同 p95 | 提示処理の中央値 |
| --- | ---: | ---: | ---: |
| 横スクロール | 12.73 → 13.31 ms | 18.31 → 16.83 ms | 0.80 → 1.52 ms |
| ズーム | 12.41 → 13.33 ms | 17.97 → 16.92 ms | 0.77 → 1.50 ms |

この操作列ではTimeline描画領域を全面更新し、各回の画素コピーが13,517,920バイトから27,035,840バイトになった。Cライブラリ経由では保持バッファとCore Graphicsの描画用バッファへそれぞれコピーする。 [結果のJSON](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/producer-timeline-presentation.7kREKq/presentation-comparison.json>)

英語2×の製品Project Treeで、Shift＋F10からサイズ順を確定した。VoiceOverを有効にして同じ行メニューを開き、無効項目を含む位置まで移動した。実行キーを送ってもメニューの操作を続けられた。並べ替えで `VO+右矢印` と `VO+Space` を送ると、ファイル名順に戻り、外部AXのフォーカスは同じProject行に戻った。試験Projectのバイト列は一致し、VoiceOverを開始前のオフへ戻した。字幕取得はタイムアウトしたため、読み上げ文言は未照合。選択だけが変わった場合にもCツリーを更新するよう修正し、修正後のReleaseでCTest 160件が通過した。 [試験記録](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-linux-wayland-atspi.hl4KHd/>)

## 検証済みのCライブラリのmainへの反映

作業用コピーと元リポジトリの候補の内容を照合した。macOSでライブラリの単体試験と移設したパッケージを使うCプロジェクトの9件が通過した。3件をそれぞれ `main` に早送り統合し、GitHub Desktopで公開した。ローカルの統合済み一時ブランチ3本を削除した。ローカル・GitHubとも `main` に一本化し、先端の一致を確認した。 [Producerの固定コミット](../../cmake/ProducerLocalLibraries.cmake)

| リポジトリ | 作業用コピーの起点 | 統合済みmain |
| --- | --- | --- |
| `libwindowhost` | `ee0b17a183c75cfe278f563da7b937df03fb8607` | `a82ab5b6cc7aead95f1216187f01c5548d488be5` |
| `libuisurface` | `9ce594c36631040b8518854793d170f547976c78` | `c0584b471ab9aeb4393a01310b30816e7820cc31` |
| `libaccessibilitybridge` | `2684a555a235d532799ec56a1abff2ae8f34e4e7` | `a803e8b43eb37a668f194eeca633be6a6275f0ef` |

固定コミットをGitから展開する標準構成で、Producer ReleaseのCTest 160件とmacOSの独立接続CTest 16件が通過した。独立接続の初回は従来のビルドでも起動時のフォーカス待ちがタイムアウトした。GUIセッションで独立デモを開き、AXの無効項目と、通常の方向キーで子メニューを開いた際の `By name`、Escごとの `Sort options` と `Demo Project` への復帰、浮動パネルの閉鎖・親窓のフォーカス・再表示を照合した。デモを終了した後、同じ確定ソースでCTestを再実行した。VoiceOverは一時的に有効化し、開始前のオフへ戻した。VoiceOverのキーだけによる子メニュー操作と字幕は未確認。 [固定版のビルド、単体・接続試験とブランチ記録](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-platform-fixed-main.yN7yH6/>)

## macOSの親子メニュー通知

AccessKitを使う独立デモで、製品の行メニューと同様に `AXMenuOpened`、`AXMenuItemSelected`、`AXMenuClosed` をAppKitへ通知するようにした。`libaccessibilitybridge` が共通ツリーのフォーカスから親子メニューをたどり、`libcocoa` が対応するネイティブ要素に通知する。閉鎖は子のネイティブ要素を破棄する前に内側から送り、開く通知はツリー更新後に外側から送る。 [通知バインディング](../../local/integration-libraries/libcocoa/include/libcocoa/canvas.h) · [Macアダプター](../../local/integration-libraries/libaccessibilitybridge/src/macos.c)

固定版の独立デモを外部 `AXObserver` で監視した。`Row actions` の開く通知から `Include details`、`Sort options` の選択、`Sort` の開く通知と `By name` の選択までを採取した。Escの1回目の閉鎖後に `Sort options`、2回目の閉鎖後に `Demo Project` にフォーカスが戻った。閉鎖通知の受信時点では削除済み要素の名前を取得できないため、各Esc直後のAXフォーカスも照合した。`Delete unavailable` の無効状態と、通常のSpaceで `Include details` の値がオンからオフになることを確認した。 [固定版の通知ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-ax-menu-notifications.HdEepn/ax-menu-events-fixed.log>)

VoiceOverを有効にした固定版では、`Include details` に `Control＋Option＋Space` を送ってもチェック状態は変わらなかった。試験終了時にVoiceOverをオフへ戻した。VoiceOverの閲覧カーソルでの無効項目の移動、子メニューの操作、読み上げ文言は継続確認とする。AccessKit C 0.23.0の行では `AXShowMenu` が公開されないため、行固有のメニュー表示と展開・折りたたみのネイティブ操作についても、Cバインディングを比較する。 [先行の操作名の照合](desktop-c-platform-libraries-initial-2026-12-07.md#確認結果)

`libcocoa` の `2ac8e35e0bafe85c5b6bfb946b1096873da80e14` と `libaccessibilitybridge` の `ffba42c466618f3cb10ec627347d736e6089be74` を各 `main` に早送り統合し、GitHub Desktopから公開した。統合済みのローカル一時ブランチを削除し、双方の `main` が一致した。ライブラリ単体のCTest 8件、移設後のC利用1件、固定版のProducer Release 160件と独立接続16件が通過した。 [単体・接続試験とブランチの記録](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-ax-menu-notifications.HdEepn/>)

## macOSの行メニューと開閉操作

`libcocoa` のネイティブツリー接続を `ab_macos_attach_canvas` から利用できるようにした。ツリーの更新時は64ビットのIDでネイティブ要素を追跡し、非表示の子行を同じ要素として再公開する。操作はメインキューで配送し、配送時のツリーで利用可否を確認する。この接続をmacOSの独立デモの既定にした。`--accesskit` で同じ画面と共通モデルを使ったAccessKit接続を起動できる。 [独立デモの起動手順](../../apps/library-connection-tests/README.md#浮動project-tree)

別プロセスのAXクライアントで `Demo Project` の `AXDisclosing` を書き換え、表示行が2→1→2になり `Sequence` のAX要素の同一性が保たれることを確認した。行と `Sort options` の `AXShowMenu` で親子メニューを開き、`Include details` のチェックマークと `Delete unavailable` が無効であることを照合した。AccessKit C 0.23.0では同じデモの行に `AXShowMenu` がなく、`AXDisclosing` は書き込み不可だった。 [外部AXの比較ログと試験クライアント](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-ax-outline-rows.DSZ0GA/>)

Producerの独立接続に、OSのAPIで比較するCの外部AXクライアントを追加した。固定版のネイティブ接続で同じ子行の再表示と、無効項目に押下操作がないことを確認した。チェック項目を外した後に閉鎖前の同じ要素へ押下を再送し、メニューを開き直してもチェックが戻らないことを照合した。子メニューから `By name` を実行すると両メニューが閉じ、外部AXで同じProject行へのフォーカス復帰を確認した。比較用のAccessKit接続も実行し、独立接続CTest 17件が通過した。 [外部AXクライアント](../../apps/library-connection-tests/desktop_panel_ax_reference.c) · [固定版の試験ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/macos-desktop-panel-ax-reference.atVuVS/>)

VoiceOverを起動した状態でも、固定版で外部AXの行開閉、親子メニューとフォーカスを照合した。Escで `By name` から `Sort options`、`Demo Project` の順に戻ることを確認した。VoiceOver用の `Control＋Option＋Shift＋M` と `Control＋Option＋Space` を試したところ、メニューと実行結果は変化しなかった。VoiceOverを開始前のオフへ戻した。VoiceOverのキーだけでの無効項目の閲覧、メニュー操作、読み上げ文言の照合を継続する。 [VoiceOver稼働中の外部AXログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-ax-outline-rows.DSZ0GA/ax-canvas-fixed-voiceover-active.log>)

追試では固定版の `Demo Project` にフォーカスした状態で、アプリを対象とする自動操作からVoiceOverの行メニューキーを送り、閉じたままであることを確認した。通常のReturnでメニューを開くと `Include details` の値は1だった。VoiceOverの実行キーを送った時点では1のままで、通常のSpaceを送り、再度開くと0になった。同じ自動操作ではmacOSのVoiceOver切替ショートカットにも反応がなく、VoiceOverへのキー到達は未確認とした。システム設定でVoiceOverをオンにして検証し、終了時にオフへ戻した。

`libcocoa` の `2d02fe0c78bd881b0e81a8b42f4c78439860a56d` と `libaccessibilitybridge` の `9dfdbd4173a97e53339b0c3e71381856ee169db8` を各 `main` に早送り統合し、GitHub Desktopから公開した。統合済みのローカル一時ブランチを削除し、双方の `main` が一致した。単体CTest 8件、移設パッケージのC利用1件、固定版のProducer Release 160件と両接続を含む独立CTest 17件が通過した。 [固定版の試験とmainの記録](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/desktop-ax-outline-rows.DSZ0GA/>)

## Timelineの離れた再生線の更新

英語2×の横Timelineで、再生線を3,072と12,288 tickの間で動かした。Producerは旧位置と新位置の幅1 ptを個別に無効化し、AppKitはこの条件で両方を囲む幅577 ptの矩形を渡した。試作では2本の領域だけをReskiaで描いて `libuisurface` の保持画像へ転送し、AppKitには要求された範囲全体を提示した。 [画面提示の実装](../../apps/desktop/src/sequence/SequenceView_mac.mm) · [AppKitが返す描画範囲](https://developer.apple.com/documentation/appkit/nsview/getrectsbeingdrawn%28_%3Acount%3A%29)

同一Releaseで、外接矩形の描画と試作の部分描画を2回ずつ交互に実行した。`--timeline-presentation-probe` に `--timeline-presentation-playhead` を追加すると、再生線を24回設定し、続いて横スクロールと再生線の移動を同じ描画周期で8回発生させる。再生線のみの区間は初回の全面更新を集計から外した。時間の計測は最初の再描画要求からCore Graphicsへの提示処理完了までとした。 [再現スクリプト、設定、ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/timeline-playhead-damage.Wwohnu/>)

| 再生線のみ、各46回 | 外接矩形 | 部分描画の試作 |
| --- | ---: | ---: |
| 1回の合計コピー量 | 12,370,880 B | 6,206,880 B |
| 描画時間の中央値 | 6.345 ms | 1.356 ms |
| 描画要求から提示処理完了までの中央値 | 11.804 ms | 5.174 ms |

スクロールと重なった各16回は全面更新になり、1回の合計コピー量は両方式とも27,035,840 Bだった。終了時の保持画像は4回ともバイト一致した。スクロール直前の保持画像を照合すると、部分描画の試作で2522×1340 pxのうち203画素に差があり、旧位置と新位置の間にも差が出た。採用版は外接矩形の描画を使い、再生線のみの区間とスクロールが重なった区間の両方で保持画像を保存する。 [途中画像の画素差と試作パッチ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/timeline-playhead-damage.Wwohnu/>)

採用版を2回実行し、途中と終了の両方で外接矩形の比較画像とバイト一致した。初回の描画先作成失敗を注入した実行でも表示が復旧し、両時点の保持画像が一致した。Producer ReleaseのCTest 160件が通過した。 [採用版の計測と復旧ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/timeline-playhead-damage.Wwohnu/>)

従来の横スクロールとズームの計測も再実行した。4回の実行で152操作すべてに対応する提示があり、終了時の4枚の画面画像がバイト一致した。 [再実行の集計と画面](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/timeline-playhead-damage.Wwohnu/scroll-zoom/>)

## macOS浮動パネル試験の起動とフォーカス

CTestがバンドル内の実行ファイルを直接起動すると、浮動パネルが表示されてもAppKitがキーフォーカスを与えない状態を再現した。起動後にタイマーで待つ試作でも同じ状態だった。短時間の一時コピーへアドホック署名し、LaunchServicesで通常のアプリとして起動すると、ネイティブツリーとAccessKitの両経路で、再表示、最小化と復元、閉鎖・再表示後のフォーカス復帰まで通過した。 [比較ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/macos-panel-focus-launch.qtURd5/>) · [AppKitのアクティブ化の契約](https://developer.apple.com/documentation/appkit/nsapplication/activate%28%29)

CTestの浮動パネル2件をこの起動手順へ切り替えた。Cの試験が終了処理まで通過したときのログを確認し、意図的に失敗して終了するアプリが合格にならないことも照合した。固定版の独立接続CTest 17件が通過した。 [採用版のCTestログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/macos-panel-focus-launch.qtURd5/final-ctest-detail.log>)

## Timelineの画素転送の時間

標準の固定版Releaseを英語2×で起動し、横Timelineのスクロールとズーム、離れた再生線、スクロールと再生線が重なる操作をそれぞれ2回測った。`PRODUCER_NATIVE_SEQUENCE_PROFILE=1` のログで、保持画像を更新する `uisurface_update` と、提示用画像の作成とCore Graphicsへの描画を行う `libcocoa_drawing_rgba8` の呼び出し時間を分けた。両方を足すと、2回の画素コピーにかかる時間の上限になる。比率の分母は描画コールバックの開始から提示処理が戻るまで。再生線を初めて設定したときの全面更新2回は、再生線だけを動かす集計から外した。 [計測スクリプトと判定用の生データ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/timeline-copy-profile.XPEhfp/>)

| 操作 | フレーム数 | Reskia描画の中央値 | 保持画像更新の中央値 | Core Graphics提示呼び出しの中央値 | コピーの比率上限の中央値／最大 |
| --- | ---: | ---: | ---: | ---: | ---: |
| スクロール | 48 | 5.15 ms | 0.72 ms | 0.75 ms | 22.2％／32.2％ |
| ズーム | 28 | 5.06 ms | 0.70 ms | 0.76 ms | 22.4％／24.1％ |
| 離れた再生線 | 46 | 2.69 ms | 0.60 ms | 0.84 ms | 34.5％／40.2％ |
| スクロールと再生線 | 16 | 5.25 ms | 0.73 ms | 0.79 ms | 22.5％／26.9％ |

全140操作に対応する提示を検出し、途中と終了時の画像は計測追加前の採用版とバイト一致した。内容の比較に用いたProjectの入力も一致し、ReleaseのCTest 160件が通過した。集計対象の138フレームでは、コピーを含む2呼び出しの割合はどれも半分未満で、描画時間の中央値は各操作ともReskia描画が最大だった。この条件では、画素の所有権を維持する現行のCPU提示を採用する。 [集計JSONと画面](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/timeline-copy-profile.XPEhfp/measurement/>)

## 固定ReleaseのProject Treeのキー操作

標準構成の固定Releaseで、`Windows Focus Baseline.pro` と7件のSegmentを英語2×のドックに表示した。Project行をクリックしてShift＋F10から `Sort Tree` を開き、方向キーとReturnで `by File Size` を確定した。7件がファイル名順からサイズ順に変わり、AXのフォーカスは元のProject行に戻った。もう一度子メニューを開き、Escを2回送った後にも同じ行へ復帰した。終了コードは0で、独立した設定ファイルに `project-tree-sort=size` が保存され、Project一式は入力と一致した。 [観測した行順とフォーカス、設定、実行ファイルのSHA-256](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/fixed-tree-popup.HYD9mE/>)

この条件では行メニューの全項目が収まった。スクロールは下記の長いメニューで別途検証した。 [先行版の画面端での親子メニュー比較](post-juce-retained-project-menu-2026-12-06.md#配置と操作)

## スクロールする行メニューの公開範囲

Project Treeと同じ保持型ポップアップに、区切り、無効項目、チェック項目を含む79行の試験データを渡した。英語2×の単一画面で、ポップアップは210×983 pt、スクロール量の上限は322 ptだった。修正前は、上下のスクロール矢印に完全に覆われた行もAXに公開され、ポインターで矢印を操作する位置をAppKitのAXヒット判定が項目として返した。先頭、中間、末尾、先頭に戻した時点、スクロールタイマー作動後、末尾を選択した時点で、行矩形とヒット判定に計24件の不一致を確認した。 [修正前ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/tree-menu-clip.LlZeyf/before/result.log>)

ポインターと同じスクロール矢印の範囲を、CツリーとAppKitが公開する行矩形から除いた。完全に覆われた行はCツリーで非表示となり、AppKitの子要素から外れる。一部が見える行は操作できる部分の矩形を返す。修正後は6時点すべてで不一致0件だった。スクロールして見えなくなった行への遅延押下は拒否され、末尾の選択では行が表示されてAXフォーカスが追従した。先頭・中間・末尾・先頭復帰のPNGは修正前後でそれぞれバイト一致し、固定ReleaseのCTest 160件が通過した。 [修正後ログ、画像、再現用コード](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/tree-menu-clip.LlZeyf/>)

長いメニューは製品と同じ実装を呼ぶプロセス内の試験で、ポインターとAXの各ヒット判定、スクロール処理、AppKitの要素を照合した。VoiceOver専用キーと読み上げ文言は引き続き確認する。

## Windowsの外部UI Automationからの親子メニュー操作

Win32独立デモ用の外部UI AutomationクライアントをCで追加した。試験は自身が起動したデモの浮動窓を取得し、通常のボタンから親メニューを開く。初回の実行では、`Sort options` の起動に `Invoke` を要求して失敗した。AccessKitのWindows接続は、ポップアップを持つ項目を `ExpandCollapse` として扱う。共有Cモデルに子メニュー項目の展開・折りたたみ操作を追加し、試験も `ExpandCollapse` を使うよう更新した。 [試験コード](../../apps/library-connection-tests/desktop_panel_uia_reference.c) · [固定版AccessKitの操作分類](https://crates.io/crates/accesskit_consumer/0.39.0)

指定UTM VM `packer-vm-1735447014` のWindows 11ビルド26100.1742で、SHA-256を照合したZIPを展開した。ARM64ネイティブとx64エミュレーションの両方で、無効項目、チェックの切り替え、閉じた項目への遅延操作、子メニューの展開と折りたたみを確認した。Escで子の `By name` から親の `Sort options`、続いて元の `Demo Project` へフォーカスが戻った。両構成を実行したバッチの終了コードは0。今回の試験ではVMの表示倍率を変更していない。 [Windowsログと再現用ZIP](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/windows-menu-contract.0U3Fwe/>)

macOSではネイティブツリーを使う同じデモで、AXの展開と折りたたみ、Esc後のProject行への復帰を照合した。独立接続CTestの浮動窓2件は起動直後のフォーカス待ちで一度失敗した。変更前のデモでも同段階で失敗し、通常起動での照合を終えてから再試験すると17件すべてが通過した。VoiceOverは起動と字幕パネルの有効状態を確認した。アプリに送った専用キーでは行メニューが開かず、専用キーの動作と字幕の文言は未確認。試験終了時にVoiceOverを開始前のオフへ戻した。 [macOSの再試験ログ](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-07/windows-menu-contract.0U3Fwe/macos-ctest-after-interactive.log>)
