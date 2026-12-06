# Settingsの表示言語と初期再生方式

2026-11-30。GeneralのDisplay languageとExperimental FeaturesのInitial playback displayの閉じた欄を固定Reskiaの専用NSView、一覧をAppKitのNSPanelに移した。設定変更は既存の `ApplicationSettingsWindow::onChange` へ渡す。縦表示機能が無効な間は初期再生方式の欄が無効で、表示言語は別起動から適用する。[実装](../../apps/desktop/src/appearance/ApplicationSettings.cpp) · [設定と起動の処理](../../apps/desktop/src/Main.cpp) · [旧欄と一覧](macos-juce-retirement-midi-performance-combos-2026-11-30.md#settingsの再開用比較)

| 候補・素材 | SHA-256 |
| --- | --- |
| 旧欄と一覧の展開実行ファイル | `d476cf41087e48673eae6a1362391c87d2675a5b0cf9c7b6a7df4739d4f91cdf` |
| 専用欄と一覧の展開実行ファイル | `94d362b7d0bab1118e7ac275d2480ee87a6a7df1f5607ecaf8efa4bb2b68d20c` |
| 同候補のアドホック署名ZIP | `20b7f26b8e339e199890afdc88cc42a6448b81659fc28fba237760d64f93f1a6` |
| 同梱 `libreskia.dylib` | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Count Study.pro` | `e80b914e25e99d99ddefef4e7da7806fa2647c4aaa4363e2124011c657102440` |

標準macOS Releaseは全160 CTest、Reskiaなしの比較構成は全159 CTestが成功した。ZIPを空の場所へ展開し、arm64と `codesign --verify --deep --strict` を照合した。Projectを別々の作業コピーにし、`--open`、`--ui-settings`、`--monitor-probe` と同じAppKit・Reskiaの設定で起動した。機器列挙を省く診断設定を両候補に使用した。

## 通常操作、保存、別起動

Cmd＋コンマでSettingsを開き、表示言語の一覧をEscで閉じるとEnglishを保持した。Experimental Featuresで縦表示を有効にし、Initial playback displayでPage Turnを選んだ。Generalから日本語を選択し、別起動の「設定」で表示言語の日本語、縦表示の有効、初期再生表示のページ送りを確認した。設定の `application-language` は3、`application-enable-vertical` は1、`application-vertical-playback` は2で両候補が一致した。Projectと参照ファイルは全バイト一致した。

英語1280 pt、日本語900 ptの1×／2×で比較した。2×の候補一覧は表示言語168×62 pt、初期再生方式155×42 ptで、行高は20 pt。旧候補のAX行から得た比較領域は左右各1 pt広いので、画面座標を揃えて画素を照合した。英語の一覧は表示言語で3,779／41,664画素、初期再生方式で2,913／26,040画素、日本語でそれぞれ3,648／41,664、3,097／26,040画素が変化した。選択・取消し、Settings内の上下関係とクリック領域を照合し、日英の独立窓を画面PNGで採取した。新候補の実行ログは `Classic combo menu: dedicated Reskia NSView in AppKit panel`。

## 復旧と残る試験

欄と一覧の初回作成を強制的に失敗させ、状態表示と復旧後の確定・設定保存を照合した。同じ画面の2×→1×→2×で両一覧のバッファ作成を失敗させ、欄と一覧の前フレーム保持、日本語とPage Turnの確定・保存を確認した。試験後は2×に戻した。Settingsのカテゴリー一覧、他の部品、独立窓のアプリ内診断PNG、物理ディスプレイ間の移動は引き継ぐ。

外部証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/` の `settings-language-ref/`、`settings-checked/`、`settings-checked-failure/`、`settings-scale-checked/`、`settings-one-x-*`、`settings-language-pixels.txt`、`settings-choice-baseline.zsh`。署名とビルドログは `settings-language-playback-native/` に保存した。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)

## Sequence Toolbarの再開用比較

候補 `94d362b7…` でSequence Toolbarを有効にし、`Windows Focus Baseline.pro`（`5af8367449ffdbb4ce9c66e6d34201bb96b19c8886df48c14a734184f3d9092e`）のTreeから `DenseStrips.sgp`（`d46c63f98c6f44a86bb980f81c6dcdb5554fce8dc0fdab5eba82e8c1fbe3e7ef`）を開いた。英語1280 pt・2×でPartの欄176×19 pt・一覧176×28 pt、Snapの欄88×19 pt・一覧88×80 ptを採取した。Esc後に開き直し、Snap NoneとPart 2／PChannel 3をクリックで選んだ。PChannel欄の連動と入力ファイルの全バイト一致を確認した。証拠は `sequence-toolbar-baseline-checked/` と `sequence-toolbar-baseline.zsh`。ノート選択後のSnap確定でCanvasへ戻る状態は、新しい一覧と併せて実際のノート入力まで照合する。
