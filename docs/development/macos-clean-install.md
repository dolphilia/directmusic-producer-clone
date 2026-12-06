# macOSクリーンインストール後の開発再開

対象はApple Silicon Mac。原版の観測には、CrossOverのDirectMusic Producer 5.3.0.900を編集・保存に、UTMのWindows XPをDirectMusicの発音を含む比較に使う。macOS版の開発はルートのCMakeと固定JUCEから再開する。[原版の比較基準](../reference/directmusic-producer-macos-baseline.md) · [現行の作業計画](../plans/macos-windows-gui-followup-9ceedcdd-plan.md)

## 初期化前に持ち出すもの

| 保全するもの | 保存先と確認 |
| --- | --- |
| Gitの作業状態 | チェックアウトを `.git`、未コミットの変更、未追跡ファイル、`third_party/JUCE` ごとバックアップする。2026-11-27時点では、C++版の変更と `apps/rust-prototype/` などが作業ツリーにある。バックアップ側で `git status --short --branch` と `git submodule status` が元と対応することを確かめる。 |
| Git対象外の素材・証拠 | `local/`、`CMakeUserPresets.json`、利用中の原版素材とProject一式を保存する。ローカルのシンボリックリンクはリンクとして保全し、リンク先のCT2000X8の `directmusic-producer-clone/archive/` とRTL9210B-CGの `directmusic-producer-clone/scratch/` も確保する。証拠として参照される旧ビルドは既存の保管記録どおりに維持する。 |
| CrossOverとUTM | CT2000X8の `directmusic-producer-clone/archive/2026-11-27-macos-clean-install/` に専用の復旧一式を置く。内訳はCrossOver 26.3.0.39832の配布ZIP、稼働系の `DMP-53900` と比較用の `DMP-Research`、UTM 5.0.8の公式DMG、停止済みの `Windows.utm`、原版導入ISOとXP復旧ISO、`SHA256SUMS`。Windowsゲスト入りのため手元のバックアップとして管理する。 |
| 編集環境の個人設定 | 必要なら `~/Library/Application Support/DirectMusic Producer/View.settings`、Rust版の `~/Library/Application Support/DirectMusic Producer Rust/Workspace.settings`、別途指定したSF2、VST3／AUのインストーラー・ライブラリを保存する。開いていたProjectへの絶対パス、プラグイン認証、音声・MIDI機器は移行後に確認する。 |

外付けの名前が変わると過去の証拠へのリンクが切れる。元のボリューム名でマウントできれば当時の絶対パスをたどれる。名前を変更した場合は、現行の参照に使うリンクだけを新しい実体に結び直す。[外部ディスクの運用](external-storage.md)

初期化前に復旧一式のSHA-256を確認する。以下のコマンドはチェックアウトのルートで実行する。

```bash
backup="/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-11-27-macos-clean-install"
tools/original-runtime-macos.sh verify "$backup"
```

同じ版のCrossOverとUTMでボトルやXP内の作業を更新した場合は、原版とCrossOverを終了し、XPもゲスト側から通常終了する。UTMで `stopped` を確認し、新しいアーカイブ先を指定する。次のコマンドの第2引数は保管済みの公式DMG。必要ならUTMの公式リリースから同版を取得する。通常と異なる場所の `Windows.utm` を保全する場合は `DMP_UTM_VM` にバンドルの絶対パスを指定する。CrossOverの配布ZIPと2つのISOの保存先を変えた場合は、`downloads/` の親を追加の引数に指定する。[UTM 5.0.8の公式リリース](https://github.com/utmapp/UTM/releases/tag/v5.0.8)

```bash
tools/original-runtime-macos.sh backup "${backup}-updated" "$backup/UTM-5.0.8.dmg"
```

元のVMを保全した2026-11-23のアーカイブも参照できる。今回の一式には、その後の作業を含む現用VMの停止時点を収録する。[以前のUTM保管記録](original-producer-utm-xp-2026-11-23.md#保存と復元)

## macOS版を新規ビルドする

1. Apple SiliconのネイティブTerminalを開き、`xcode-select --install` でCommand Line Toolsを入れる。フルXcodeを使う場合は初回設定を済ませ、`xcode-select -p` と `xcrun --sdk macosx --show-sdk-version` で有効な開発環境を確認する。今回の構成ではmacOS 15.6.1、Xcode 26.2（17C52）、macOS SDK 26.2を使った。[AppleのCommand Line Tools手順](https://developer.apple.com/documentation/xcode/installing-the-command-line-tools)
2. Homebrewを導入し、インストーラーが案内する `brew shellenv` を適用する。 `brew install cmake ninja` を実行する。デスクトップ版にはCMake 3.24以上が必要。[Homebrew](https://brew.sh/)
3. バックアップからチェックアウトを戻す。GitHubからコミット済みの状態を取り直す場合は `git clone https://github.com/dolphilia/directmusic-producer-clone.git` を使い、手元で進めていた変更と未追跡の資料をバックアップから戻す。GitHubの認証が必要なら新しいmacOSで設定する。標準の製品構成で使うCライブラリのGitリポジトリをProducerと同じ親ディレクトリに用意し、確定コミットを復元する。 [確定コミットとGit bundle](../plans/macos-post-juce-integration-plan.md#7-自作cライブラリの統合作業)
4. 新しいビルド先を選び、下記を実行する。スクリプトが固定JUCE submoduleを取得し、プリセットで構成してコンパイルとCTestを行う。初回構成ではGeneralUser GSも固定コミットから取得してSHA-256を検証する。途中で止まったビルド先はログ確認に使い、最初から再検証するときは新しいパスを指定する。[通常のビルド手順](building.md)

```bash
tools/setup-macos.sh macos-release \
  /Volumes/RTL9210B-CG/directmusic-producer-clone/build/macos-release-after-reset
```

外部ビルドでは指定したパスの親を用意し、`df -h` でマウント先と空き容量を確認する。ローカル代替では `tools/setup-macos.sh macos-debug` を実行すると、 `build/macos-debug-setup/` で構成・ビルド・CTestを行う。旧CMakeキャッシュにはチェックアウトやSDKの絶対パスが入るため、構成を新しく作る。個人設定は新しいパスで読める内容を確認してから戻す。

スクリプトが最後に表示した `DirectMusic Producer.app` を `open "/絶対パス/DirectMusic Producer.app"` で起動する。作業用Projectを開いて編集・保存・別起動を確認する。Core Audioが利用できるログインセッションでは、隔離した `--ui-settings` と `--audio-probe` でcallback上の発音を確認できる。実際のスピーカー出力・聴取と物理MIDIは、使う機器で別途確認する。[診断引数](building.md#診断引数)

### Rust版も再開する

バックアップから `apps/rust-prototype/` とその `Cargo.lock` を復元する。Rustupで今回使用したRust 1.94.1（`aarch64-apple-darwin`）を用意する。以下では、そのコマンドに限り `RUSTUP_TOOLCHAIN` で選択する。CMakeのRustターゲットが `cargo build --locked` を呼び出し、JUCEブリッジとアプリを組み立てる。[Rustup](https://rustup.rs/) · [Rust版の検証と再開手順](rust-prototype-cpal-2026-11-26.md#実機での再開手順)

```bash
rustup toolchain install 1.94.1 --profile minimal
rust_build="/Volumes/RTL9210B-CG/directmusic-producer-clone/build/rust-release-after-reset"
cmake --preset macos-release -B "$rust_build" \
  -DPRODUCER_BUILD_DESKTOP=OFF -DPRODUCER_BUILD_RUST_PROTOTYPE=ON -DBUILD_TESTING=OFF
RUSTUP_TOOLCHAIN=1.94.1 cmake --build "$rust_build" --parallel 4
open "$rust_build/apps/rust-prototype/Producer Rust Prototype.app"
```

## 原版の復旧一式を展開する

RTL9210B-CGの `scratch/` 直下に新しい空きパスを指定する。スクリプトはCT2000X8のハッシュを照合してから展開し、目的地が既にある場合は停止する。外部作業用ディスクがない場合は `local/` 配下に復元できる。今回の展開サイズは約4.1 GiB。動作確認用の作業コピー分も含めて空き容量を確認する。

```bash
backup="/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-11-27-macos-clean-install"
runtime="/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-restored"
tools/original-runtime-macos.sh restore "$backup" "$runtime"
```

### CrossOverで編集・保存を確認する

1. Apple SiliconでのRosettaの状態を `arch -x86_64 /usr/bin/true` で確認する。必要ならCrossOverの初回起動時にmacOSが表示する案内でインストールする。[AppleのRosetta手順](https://support.apple.com/ja-jp/102527)
2. 下記のコマンドでボトルを登録し、復元したCrossOverを開く。旧ボトルが先に復元されている場合はスクリプトが競合を報告する。既存ボトルのパスを確認し、それを使うか、対象を退避してから復旧一式を登録する。復元したボトルの `Z:` は展開先だけを指し、以前のMacの `/dev/rdisk...` 割当は展開時に外れる。起動時にCrossOverの登録を求められたら、CodeWeaversアカウントの購入情報で有効化する。[CodeWeaversの導入と登録](https://support.codeweavers.com/en_US/installing-crossover)

```bash
tools/original-runtime-macos.sh register-crossover "$runtime"
open "$runtime/tools/CrossOver.app"
```

3. `DMP-53900` を選び、**Run Command** から `C:\DMP\DMUSProd.exe` を実行する。Finderからの起動が必要なら、このコマンドをCrossOverでランチャーとして保存する。元のランチャーには旧ボトルの絶対パスが記録されている。[CrossOverの操作ガイド](https://support.codeweavers.com/crossover-mac-user-guide?kb_language=en_US)
4. Aboutで5.3.0.900を確認する。CrossOver内で `C:\DMPWork\QuickStart` の作業コピーを作り、`QuickStart.pro` と `heartland.sgp` を開く。例えば先頭のテンポを変更して保存し、原版を終了してから再起動し、保存値を読む。追加比較用のProjectは `DMP-Research` の同じ `C:\DMPWork` にある。CrossOverでの既知の到達範囲は起動・編集・保存・再読込。発音の確認はUTMの経路で行う。[CrossOverの比較記録](original-producer-macos-runtime-2026-11-22.md)

### UTMでWindows XPと原版の発音を確認する

1. `open "$backup/UTM-5.0.8.dmg"` で公式DMGを開き、UTM.appを `/Applications` に置く。 `open -a /Applications/UTM.app "$runtime/vm/Windows.utm"` で展開したVMを開く。古い `Windows` と同じUUIDが既にUTMに登録されている場合は、一覧でどちらの実体を使うか確認してから操作する。[UTMのmacOSインストール手順](https://docs.getutm.app/installation/macos/) · [VMの場所と管理](https://docs.getutm.app/basics/actions/)
2. **最初の起動前**に、復元したVMの設定でネットワークを切り、共有ディレクトリとクリップボード共有を無効にする。サウンドカードは `usb-audio` を維持する。元のVM設定はアーカイブに保存されている。CDが必要なら、展開先の `downloads/dmp-xp-recovery.iso` を読み取り専用のIDE CDに割り当てる。
3. Windows XP SP3を起動して `C:\DMP\DMUSProd.exe` を開き、Aboutと編集画面を確認する。 `C:\DMPWork\QuickStart` の作業コピーから `heartland.sgp` のPlay／StopとmacOSの実際の出力を確認する。 `DemoStyle.stp` でStyle Editorも開く。ゲストではクリックやキー入力を一つずつ送り、表示が更新されてから次へ進む。
4. VMからの復元ができずXPから組み直す場合は、使用できるWindows XP Professional SP3日本語版x86の媒体とライセンスを用意する。エミュレーション・機器構成、XPの `dxdiag`、旧Setupを経由しない `INSTALL-XP.CMD` の手順は既存記録を参照する。原版の2つのISOにはXPのOSインストール媒体を含めていない。[XP構成と原版の復旧手順](original-producer-utm-xp-2026-11-23.md)

## 初期化前の復元リハーサル（2026-11-27 JST）

- **復旧一式**。CT2000X8に約2.0 GiBを保管し、7ファイルのSHA-256を照合した。RTL9210B-CG上の別パスへ展開し、2ボトルのファイル内容とVMバンドルを元と比較した。復元用のドライブリンクを確認し、qcow2には外部のバッキングファイルがなく、`qemu-img check` はエラーなし。[アーカイブのSHA-256](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-11-27-macos-clean-install/SHA256SUMS) · [展開の記録](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-11-27-macos-clean-install/verification/restore.log)
- **CrossOver**。復元したアプリはGatekeeperでNotarized Developer IDと判定された。復元先の `DMP-53900` を指定して起動し、Windows 10.0.19045と原版のメイン画面・Project Treeを確認した。このリハーサルでのCrossOverの操作は起動まで。既存ボトルと競合した際は、登録スクリプトが停止することを確認した。[原版の起動画面](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-11-27-macos-clean-install/verification/crossover-start.png)
- **UTM**。別UUIDの検証用コピーを作り、ネットワークと共有を無効にして `usb-audio` で起動した。原版で `heartland.sgp` の137 BPMを表示し、Play／Stopと `DemoStyle.stp` のStyle Editorを確認した。UTMプロセスのCore Audio出力を44.1 kHz・ステレオで1,410,560フレーム収録した。Play後のピークは28,513、Stop後に残響が収まった区間のピークは6以下（16-bit整数値）。[再生画面](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-11-27-macos-clean-install/verification/utm-heartland-playing.png) · [Style Editor](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-11-27-macos-clean-install/verification/utm-style-open.png) · [収録WAV](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-11-27-macos-clean-install/verification/utm-heartland.wav)
- **macOS版**。現行の作業ツリーを新規Releaseのディレクトリで構成・ビルドし、CTest 158件がすべて成功した。Launch Servicesからの起動とCore Audioのcallbackでの発音・停止・再演奏を確認した。Rustは1.94.1で `Cargo.lock` の読み込みとCMake構成・ターゲット作成まで確認した。[CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-11-27-macos-clean-install/verification/ctest.log) · [Core Audioの診断結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-11-27-macos-clean-install/verification/core-audio.json)

検証は現行macOS上で実施した。クリーンインストール後は、ライセンス認証、復元先での起動・編集と、使う出力機器での聴取を上の手順で確認する。
