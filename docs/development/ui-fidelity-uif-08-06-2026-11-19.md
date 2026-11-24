# UIF-08-06　Length 12→32とTabでの試聴

macOS Releaseの1280／900 ptで、Lengthの12をHomeとShift+Endで選択し、32を入力してTabでIntroへ移ると試聴が始まる操作を修正受入した。Stop Previewで進捗がゼロに戻ること、明示的に生成したSegmentの32小節を保存して別起動で復元できることを確認した。原版のStylePlayer実機図は今回の5点を含め累計17/54点を目視した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-06/verification.json)

## 原版資料と基準版

O。図13でLengthの12が選択され、図15では32を入力してLengthにキャレットが残る。図16でIntroにフォーカス枠と進捗が表示され、図17ではバーが伸びる。図18はStopの操作後でバーが空に戻り、32を保持している。調査本文は入力直後を停止、Tab後の進捗を935→18,472と記録する。図15ではStopの文字が図13より濃い。バー内側の緑色の画素数は図13・15・16・17・18の順に0・0・26・479・0だった。元の時系列ログはcheckout外にあり、原版の開始時点をフレーム単位では確定できない。5図と本文は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の収録物とSHA-256が一致した。[調査本文](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#length-の入力と境界) · [原版の5図](../../local/evidence/ui-fidelity/UIF-08-06/reference/overview.png) · [Stopと進捗の拡大](../../local/evidence/ui-fidelity/UIF-08-06/reference/transport-detail.png)

L・D。UIF-08-02のS4を幅ごとに複製し、Externalを編集中の停止状態からRelative Style、Chordmap1、Song、12小節、Intro／Endオンを比較した。基準版のHomeとShift+Endで12を選択できた。稼働中の日本語入力方式で数字キーを押すと全角の変換中テキストになり、最初のTabでは変換候補を扱う状態だった。入力済み数値の比較には半角と全角の確定済みテキストを使った。[比較Projectの来歴](ui-fidelity-uif-08-02-2026-11-19.md) · [基準版の選択](../../local/evidence/ui-fidelity/UIF-08-06/wide-baseline-selected.txt) · [基準版の全角入力](../../local/evidence/ui-fidelity/UIF-08-06/wide-baseline-edited.txt)

## 編集中・Tab・停止

L・I。Length欄を明示し、有効な小節数を変更してTabを押した場合に、表示中の設定で一時アレンジを生成し、既存の独立した試聴経路で鳴らすようにした。試聴と明示的なComposeは同じ設定読取と生成経路を使う。試聴中は進捗とStop Previewを表示し、Stop、自然終了、ダイアログ終了で表示を戻す。全角数字は数値の読取時に半角へ変換する。試聴のためのSegmentはProjectや本体のPrimaryに登録しない。[Length欄と試聴表示](../../apps/desktop/src/editors/StylePlayerDialog.cpp#L36) · [設定読取と試聴の実装](../../apps/desktop/src/Main.cpp#L7933)

L。両幅でEndでキャレットを末尾にし、HomeとShift+Endで12全体を選択した。32の入力中は進捗0で停止、TabでIntroへフォーカスが移ると試聴が始まった。Core Audioの48 kHz／256 framesのcallbackでDLSと非ゼロ出力の増加を測り、同時に本体PrimaryのExternalは停止したままだった。Stop Previewで進捗は0へ戻った。Cancel後の本体AXは操作前と一致し、各7ファイルの内容と更新時刻を保持した。900 ptでは無変更のTab、試聴中のCancel、1小節の試聴の自然終了も照合した。バーの背景を区別できるように調整した最終Releaseで、両幅の選択・試聴・停止・Cancelを再確認した。[900 ptの入力中](../../local/evidence/ui-fidelity/UIF-08-06/final-narrow-edited.txt) · [TabとIntro](../../local/evidence/ui-fidelity/UIF-08-06/final-narrow-tabbed.txt) · [試聴バー](../../local/evidence/ui-fidelity/UIF-08-06/final-narrow-visual-preview.jpg) · [進捗と発音の照合](../../local/evidence/ui-fidelity/UIF-08-06/verification.json)

## 生成・保存と別起動

L。機能確認版の両幅で試聴中にCompose & Playを押し、試聴が終了して本体のPrimaryがQA Length 32で1回始動したことを確認した。即時停止し、1280 ptでは半角の32、900 ptでは全角の３２から生成したSegmentを保存した。独立読取でRecipeは32小節、Segmentは4/4・120 BPM・98,304 clocks、譜面上64秒。Style、ChordMap、テンプレートの各GUID、Projectへの新規参照1件と既存6ファイルの保持を確認した。別プロセスで両方のRecipeにLength 32、Song、Chordmap1、Intro／Endオンが戻った。再読込前後で保存済みファイルは同一。最終Debug／ReleaseビルドとCTestは各147件成功した。[本体での再生](../../local/evidence/ui-fidelity/UIF-08-06/narrow-primary-playing.txt) · [別起動のRecipe](../../local/evidence/ui-fidelity/UIF-08-06/narrow-reopen-recipe.txt) · [RIFFの照合](../../local/evidence/ui-fidelity/UIF-08-06/verify.py)

原版の正確な試聴開始時点、独立窓のPlay／Re-Composeやほかの欄からの自動試聴、進捗の尺度と外観、音響録音・聴取は保留。次は図55・57・59・60・62・69でLength 0・Play・Re-Compose・24への復帰を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md)
