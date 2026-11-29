# 展開候補でのアプリ設定と補助ツールバーの統合試験

前回と同じ署名済みarm64展開候補を使った。実行ファイルのSHA-256は `baed6da375867897dfb3f3b5fb124f172b315c3f691921b52b69206f73a2f016`。両Release構成のCTest各159件と強制失敗・復帰は同じ候補の先行結果を引き継いだ。AppKit窓を両方式で使い、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` を旧方式で0、Reskiaで1にした。証拠のルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-auxiliary-integration.ON7GuC/`。[前回の候補・強制失敗と復帰](macos-reskia-minimised-workspace-2026-11-29.md)

## 設定の一覧・ショートカット表

`local/evidence/wgui-5a6974aa/WGUI-06-01/integrated/work/` の `Windows Focus Baseline.pro` を日本語900 pt・2倍で開いた。Command＋コンマから設定を表示し、ショートカットを選んだ。2行目をクリックし、Page Downで表示先頭が行1から行8へ移り、Page Upで行1が再び表示された。割り当て・削除・既定に戻すボタンは無効だった。オーディオ／MIDIからMIDI・再生設定を開き、Escで元のページへ戻った。もう一度Escで設定を閉じた。Settingsの外形は614×338 pt。各段階のAX値・矩形は両方式で一致し、入力8ファイルのハッシュを維持した。

通常ログで設定の背景と枠、分類行、選択行とセル、表見出し、スクロールバー、MIDI・再生設定の背景とラベルがReskiaからAppKitへ出力された。表の縦横バーが同時に表示されると、角には `juce::ListBox::paint` の背景色が残る。この背景もAppKitバッキングのコンポーネント描画に含まれる。選択直後・Page Down・Page Upの角は比較領域の各960画素が一致し、選択行の塗り6000画素も一致した。縦スクロールバーの比較領域のRGB成分差は最大6。証拠は `settings-workspace-{direct,legacy}/edit/`、`settings-actions.zsh` と `pixels/settings-*.json`。[表とダイアログの先行受入](macos-reskia-application-settings-2026-11-29.md) · [表側の背景描画](../../third_party/JUCE/modules/juce_gui_basics/widgets/juce_ListBox.cpp#L609)

同じEV2785で2倍から等倍に切り替え、同じ操作を繰り返した。横バーの矢印をクリックすると行1のX座標は両方式で378→370→378 ptとなり、縦位置を保持した。左右の状態で角の各240画素が一致した。MIDI・再生設定の取消しと元のページへの復帰を等倍でも照合し、2倍へ戻した。証拠は `settings-1x-workspace-{direct,legacy}/edit/`、`display-scale.txt` と `pixels/settings-1x-*.json`。

## Output StatusとSynth Status

`Meter Study.pro` の先行メーター素材を英語1280 pt・2倍で開いた。PChannel 5だけが鳴るとVoices 1、10が重なるとVoices 2になった。5をMuteすると5のメーターだけが0、5をSoloにすると10のメーターだけが0になった。停止後にResetを押して離すと現在とピークが0になった。5を右クリックして入力した仮名をEscで取り消し、開き直して `Meter Preview` を確定した。別起動でメーター名と改名欄の値を確認した。入力ProjectのSHA-256は `2982530e0393ae8782d2876951881ecf01888cc9ba63c1da25a67c9c76782641`。ProjectとSGP・DLPは両方式で入力ハッシュを維持し、改名は試験用設定に保存した。

右グリップから浮動化し、Output Statusが179×55 pt、Synth Statusが737×55 ptで両方式が一致した。浮動Outputの名前とSynthのResetを確認し、キャプションから再ドックした。メーター、読取欄、改名欄、浮動枠とキャプション、ドック案内がReskiaからAppKitへ出力された。ドラッグ像の生成はReskiaの一時画像で、AppKit上の提示とは別に記録された。証拠は `verified-meter-{direct,legacy}/{edit,reopened}/` と `status-actions.zsh`。

通常操作の再生を実機Core Audioの48 kHz・512フレームのコールバックで確認した。両方式でレンダー期限超過と外部コールバック欠落は0件。停止後の最終ピークは0。操作にかかった時間に応じて累積非無音フレームは異なった。数値は各 `edit/*.state.json` に保存した。[先行のメーターと音声の受入](macos-reskia-output-synth-status-2026-11-29.md)

同じ候補で0〜12,288 tickの範囲WAVを48 kHzで別途書き出した。両方式と先行出力に全バイト一致し、SHA-256は `e19ee1bedd65ee4867c683fcb24d6618e2cb4823bbe0411a9ee3f59896f50ab5`。証拠は `status-offline.zsh` と `offline-meter-{direct,legacy}/`。

## Output Statusの32 PChannel表示

先行の32チャンネル素材を英語900 pt・2倍で開き、再生して全チャンネルの表示を確認した。横ホイールで右端へ移るとスクロールバーは `(103,163,837,11)` ptで値827、PChannel 32は `(888,137,51,22)` ptに出た。32をミュートして解除し、つまみをドラッグして左端の値0に戻した。両方式で座標と状態が一致し、比較した36,828画素のRGB成分差は最大6だった。ReskiaからAppKitへのメーターとスクロールバーの出力を確認した。入力の `Meter Sequence.sgp` は `cd986eb64abf7492280242e35927b2aa8da8e237da952c36960c4c7f23881b84`。先行素材と保存対象の全ファイルを維持した。証拠は `many-channels/verified-{direct,legacy}/`、`many-channels/run.zsh` と `pixels/output-many-scrollbar-right.json`。[先行の32チャンネル試験](macos-reskia-output-channel-name-scroll-2026-11-29.md#32チャンネルの横スクロール)

先行の通常4実行に設定2実行、メーターの操作と別起動、32 PChannel表示を加えた。同じ候補の通常9実行で描画名85件を識別し、この範囲で暗黙のJUCE描画・合成と分類できない描画ログ行は0件だった。集計は `covered-routes.json` に保存した。

## Secondaryの枠数入力と12枠の操作

枠数欄の直接入力で、既存のスライダーが生成するテキストエディターを共通のReskia文字描画に接続した。入力の開始、選択、確定と取消しは既存のスライダーの処理を使う。通常とReskiaのarm64 Releaseを再構築し、CTestは各159件成功した。署名を検証した更新展開候補の実行ファイルSHA-256は `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。ビルド、CTest、候補とソースのハッシュは `secondary-build-*.log`、`secondary-ctest-*.log`、`secondary.sha256` と `secondary-source.sha256` に保存した。[枠数入力の実装](../../apps/desktop/src/appearance/SecondaryToolbar.cpp#L56)

英語1280 pt・2倍で `local/evidence/gui04d/input/` の `Secondary Slots.pro` を開いた。Cue AをTreeから開き、Hostを前面に戻した。3枠の表示を9に書き換えてEscで取り消し、改めて12を入力してReturnで確定した。右端の12枠目のオプションボタンは両方式で `(1123,168,20,20)` pt。停止中の初期の開始ボタンは無効だった。Quick ResponseからAfter Prepare Timeへ変更してEscで戻し、別の試行でAlign to Beatを選ぶと開始位置のラジオが無効から有効になった。取り消すと元の設定に戻った。選択リストからCue Aを指定し、ImmediateとQuick Responseで12枠目から再生・個別停止した。横つまみで左端にも戻せた。

枠数の文字・選択・キャレットは入力中の画像で比較し、数値と操作領域は両方式で一致した。19×20 ptの入力欄の比較領域では、9の入力中に1520画素中99画素、12では160画素に差があり、差は数字付近に収まった。通常ログで枠数ラベルとエディター、スロットの番号・区切りと候補メニュー、試聴設定のAppKitへの出力を確認した。試聴設定の説明文は同じAppKitのコンポーネント描画に含まれる。別起動で12枠が復元され、右端のオプションボタンを表示できた。Projectの入力SHA-256は `3d204e53303a8bf434900518caf8a007bda505e3182bd5fa2aee0a9d3bd65010`。Projectと子文書の入力ハッシュを維持した。証拠は `fixed-cues-{direct,legacy}/{edit,reopened}/`、`secondary-actions.zsh` と `pixels/secondary-*.json`。[先行のSecondary試験](macos-reskia-secondary-toolbar-2026-11-29.md)

12枠目のCue Aの発音を実機Core Audioの48 kHz・512フレームのコールバックで確認した。停止までのWaveはReskiaが50,688フレーム、旧方式が50,176フレーム。両方式でレンダー期限超過と外部コールバック欠落は0件、停止後のピークは0だった。別プロセスでCue Aの0〜30,720 tickを書き出し、両方式と先行出力が全バイト一致した。WAVのSHA-256は `ffcec9b994066538215185843d2c50180e42819ffa27659ac55bd2a7c9a844da`。証拠は `secondary-export-cues-{direct,legacy}/edit/` と `secondary-export-actions.zsh`。

更新候補でAppKit描画面の作成を一度だけ強制失敗させ、明示されたJUCEへの切替後にReskiaで枠数入力、オプション、実機再生・停止が成立した。12枠を保存し、障害を注入しない別プロセスで復元した。証拠は `failure-cues-direct/{edit,reopened}/`。更新候補で設定からMIDI・再生設定を開きEscで戻る経路も再確認した。強制失敗を含めない通常5実行で描画名64件を識別し、観測した暗黙のJUCE描画・合成と分類できない描画ログ行は0件だった。集計は `secondary-covered-routes.json`。先行候補での設定やOutput／Synthの対照は候補を併記して引き継ぐ。
