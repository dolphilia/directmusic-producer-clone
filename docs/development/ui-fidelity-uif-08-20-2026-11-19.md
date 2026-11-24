# UIF-08-20　Farm DemoのTab、Shift+Tab、Space

原版の図02・04・16を目視し、Farm Demo実機資料は累計4/39点。MacのScript Designerでは両幅でRoutinesとCall Routine(s)をTab／Shift+Tabで往復し、それぞれのSpaceでCowを1回試聴できるよう修正して受け入れた。[照合結果](../../local/evidence/ui-fidelity/UIF-08-20/verification.json)

## 原版の表示と録音

O。図02は起動後のTab、図04は続けたShift+Tab。両図のJPEGは同一で、個別のボタンにフォーカス枠は見えない。図16にも対応ボタンを特定できるフォーカス枠はなく、All Stop付近のポインターと青い光は操作ツールの表示。本文は、All Stopのクリック後にTabを2回押してSpaceを押すと、録音がCowの素材に一致したと記録する。今回の原版側の発音判定には本文を用いた。3図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` のバイト列と一致した。[原版のキー操作](../../legacy/windows/docs/analysis/original-gui/ui-14-farm-demo-live.md#tabshifttabspace) · [照合ハッシュ](../../local/evidence/ui-fidelity/UIF-08-20/reference/windows-reference.sha256)

## Macのキー順と操作

L・I。前ケースと同じ配布版 `FarmGameProject` の21ファイルを幅ごとに複製した。1280 ptの基準版は、FarmMusicを開いた後のTabでRefreshの次にSourceへ入り、続けたTabが字下げになった。Cowを選んだ状態でRoutinesとCall Routine(s)のSpaceを各1回押しても出力は0で、RoutinesのReturnでは鳴った。修正版はRefreshの後にRoutines、Call Routine(s)と進み、Sourceをエディター内のTab順の末尾へ移した。RoutinesのSpaceとCall Routine(s)のSpaceを既存のルーチン実行につなぎ、実行ボタンには共通のフォーカス枠を使った。[基準版のSource](../../local/evidence/ui-fidelity/UIF-08-20/wide-baseline-after-source-tab.txt) · [フォーカス順](../../apps/desktop/src/editors/ScriptEditor.cpp#L162) · [一覧のキー操作](../../apps/desktop/src/editors/ScriptEditor.cpp#L322)

L。macOS 15.6.1のReleaseを1280／900 ptで別プロセス起動した。FarmMusicを開き、TabでScript Properties、Container、Message Window、Refreshを経てRoutinesへ進んだ。下矢印で `dmSfxCow` を選び、TabでCall Routine(s)の点線枠を確認した。Shift+Tabで戻った後の上／下矢印で `dmSfxCougar`、`dmSfxCow` と選択が動き、ここまで発音は0だった。Routinesのフォーカスは矢印への応答で確認し、青い行は選択として記録した。その後に一覧のSpace、次に実行ボタンのSpaceで各1回鳴らした。各回ともSecondaryが1件起動して自然終了し、Primaryは `No primary` のまま、Cowの選択を保持した。SourceのTabは字下げとして残り、Undoで元の内容に戻せた。SourceからShift+TabでVariablesに戻った。[1280 ptの実行ボタン](../../local/evidence/ui-fidelity/UIF-08-20/wide-tab-call.jpg) · [900 ptの一覧への復帰](../../local/evidence/ui-fidelity/UIF-08-20/narrow-back-cow.jpg) · [SourceのUndo後](../../local/evidence/ui-fidelity/UIF-08-20/narrow-source-undo.txt)

## 音と保存物

L・D。各回のWave出力は48 kHz／256 framesのCore Audio callbackで69,517 frames。MixのWAVには各幅で2回の発音があり、前後と中間に無音があった。最初と最後の非ゼロ標本で切り出した62,677フレームのステレオPCMが4回とも一致した。配布版 `SfxCow.wvp` の44.1 kHzのPCMを独立に線形補間して時刻を合わせると、正規化内積は両チャンネルで0.9999を超えた。通常終了後に各幅21ファイルのSHA-256と更新時刻が一致した。Debug／Releaseの構成・ビルド・CTestは各147件成功した。[1280 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-20/wide-cow-keys.wav) · [900 ptのWAV](../../local/evidence/ui-fidelity/UIF-08-20/narrow-cow-keys.wav) · [照合コード](../../local/evidence/ui-fidelity/UIF-08-20/verify.py)

原版専用窓のボタン間の順序とフォーカス表示、Windows録音とのPCMの直接比較、音響録音・聴取は保留。次は再起動後のAll StopからCougar、Cow、Cougarへ往復した図35・37〜42を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md)
