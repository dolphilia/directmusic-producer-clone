# Settingsの分類一覧

## 先行候補の比較基準

候補 `0c4e55e303cf1555a821bcddc242b196541c5a2a68693bf072ea71c1ec80e66f` で `Start Length Proof.pro`（`1e606e0a1fc0083d823e0f39a9f1445b55add266bcb95c15b819166847c44204`）の作業コピーを開いた。英語1280 ptと日本語900 ptの設定を別々に用意し、同じ2×の画面で `Command＋,` からSettingsを表示した。起動には `--open`、`--ui-settings`、`--monitor-probe` を指定し、AppKit窓とReskia部品を有効にした。操作中は機器照会を省く試験用ライブラリを適用した。入力設定のSHA-256は英語 `629b6dc0d639556850b88612eb3b5e88fc032c2ad68e62d4ba129dcede2864f0`、日本語 `7e14268088b1bb9fbd8b01e910501baf64ef8f6e2c8cb967db7125bdb094f807`。[英語の画像・AX・実行ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/settings-header-tests/category-pchannel-reference-en/>) · [日本語の画像・AX・実行ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/settings-header-tests/category-pchannel-reference-ja/>)

General／一般から下矢印でExperimental Features／実験的な機能とKeyboard Shortcuts／ショートカットへ移動した。Audio / MIDIをクリックし、上矢印でショートカットへ戻り、Generalをクリックして閉じた。各ページの固有部品、復帰したメインウィンドウ、Projectの入力と終了のSHA-256一致を確認した。閉じる前の `--snapshot-settings` で英語 `034b3098da3dc8a541b5fad96d3417902b4a37d782b422d601c2e856d743be3c`、日本語 `8056d311a610d33008037081aa15be6cc0a29e84b20a83ebca4c2e1cb8b7ef57` の診断PNGを採取した。[操作手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/settings-header-tests/category-baseline.zsh>)

4行のAX領域は151×24 pt。背景は白、選択は `#0066b8`、文字は6 ptの左余白で欧文13 pt・日本語11 pt。先行候補の `ApplicationSettingsWindow::Content::paintListBoxItem` はJUCEの矩形・フォント・文字描画を使い、`paintClassicControl` からAppKitのバッキングへ提示した。分類一覧の外周1 ptのベベルは親の `Settings page background and frame` が描いた。[先行候補の表示経路](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/settings-header-tests/category-pchannel-reference-en/runtime.log>)

## 専用ビューへの移行

白地、選択、文字と外周の1 ptを固定Reskiaで描き、専用 `NSView` に提示する。既存のListBoxが行の位置と選択、入力、AXを仲介する。初回候補 `148f2d44…` の日本語2×で字幅が最大22 px狭くなったため、日本語主体の分類を13 pt、欧文を含む「オーディオ / MIDI」を12 ptに調整した。欧文の分類は13 ptで組版する。[専用ビューと入力ホスト](../../apps/desktop/src/appearance/ApplicationSettings.cpp#L97)

受入候補のad hoc署名済みarm64 ZIPは `7a341e36e585b0988ddf49536b3a4cd68ce65d0dd99aa6baa247b1af65336ee3`。空のディレクトリに展開した実行ファイルは `e019686dc04668d8a57dd188aa02aba27b2bf46edb93b6819e3e81b54aebd5ac`、Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。標準Releaseの160件と比較用の159件のCTestが通過した。旧 `Settings category rows` の描画名は標準の実行ファイルから消えた。標準側の一覧背景と枠の互換フックは `ret` のみで、一覧のラスタ実装のコンパイル依存にJUCEは0件。Settings右側のパネルとラベルは別の台帳行で追う。[署名・Release・旧描画の監査](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/settings-categories-aligned/>) · [比較構成CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/settings-categories-aligned-compat-ctest.log>)

## 通常操作と画素比較

英語1280 ptと日本語900 ptを各1×／2×で照合した。4分類の行と操作領域、背景、選択位置、右側への切替、閉じた後のフォーカスが一致した。英語2×の初期画面は分類順に79、235、205、135 pxで一致した。日本語2×の42、130、146、167 pxは43、131、147、166 pxになった。1×で各分類の幅の差は1 px以内だった。初期選択時の輪郭の画素差と右側のパネルの画素差を別に記録した。[各状態の画像・AXと測定結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/settings-header-tests/categories-evidence/aligned-screen-comparison.json>)

| 条件 | 一覧の比較画素 | RGB差のある画素 | 右側パネルの画素差 |
| --- | ---: | ---: | ---: |
| 英語2× | 151,776 | 4,127 | 0 |
| 日本語2× | 151,776 | 4,640 | 0 |
| 英語1× | 37,944 | 1,866 | 0 |
| 日本語1× | 37,944 | 1,404 | 0 |

## 診断、失敗からの復旧、設定の別起動

`--snapshot-settings` の2×診断PNGは1228×620 pxで、SHA-256は英語 `8890adee6fa016f767faceb86b3515f19411e4a2f61e0e752a3809578f1e1b06`、日本語 `a657847fff1dd3ba03d56c48afac060f24e14bd67cfd3fb3ba00442419178f17`。`PRODUCER_SETTINGS_CATEGORIES_SURFACE_FAILURE=initial` でAppKitの状態表示を採取し、復旧後に4分類を操作した。同じ状態の診断PNGは英語の通常採取と全バイト一致した。`resize` を指定した同一画面の2×→1×→2×では、前フレーム保持のログと2×復帰後のAX・画素一致を確認した。倍率の異なる物理ディスプレイ間の移動は統合試験へ引き継ぐ。[初回失敗と再描画](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/settings-header-tests/category-aligned-initial-en2/>) · [倍率往復と復旧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/settings-header-tests/category-aligned-resize-en2/>)

GeneralとExperimental Featuresを開き、表示言語を日本語、縦表示の初期再生方式をページ送りに変更した。別プロセスで日本語の分類を開き、値を確認し、各コンボをEscで閉じた。Audio / MIDIからMIDI/Performance Optionsを開いて取消し、同じページへ復帰した。Projectの入力と終了のハッシュは一致した。[設定の保存・別起動](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/settings-categories-aligned-regression/>) · [Audio / MIDIの通常入口](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/settings-header-tests/category-midi-entry-aligned/>)

Keyboard Shortcutsでは矢印・ホイール・つまみ操作で縦横にスクロールし、ページを切り替えてから選択とクリップを再確認した。[Keyboard Shortcutsの回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/settings-header-tests/category-shortcuts-regression-aligned/>)
