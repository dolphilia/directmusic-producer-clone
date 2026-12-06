# 横TimelineのAppKit操作部

## 文書の横バーと上下バー

独立方式の横Timelineで、時刻とトラック表示の親バーをAppKitへ接続した。両バーは従来の範囲モデルを使い、横のページ送りは表示範囲の75%、上下は全表示範囲を進める。横の最小時刻を範囲の原点へ対応づけ、共有方式では既存のバーを使う。可動域が0のAppKitバーはアクセシビリティ上も無効になる。[Timeline](../../apps/desktop/src/editors/Timeline.cpp) · [AppKitの範囲とキー](../../apps/desktop/src/appearance/AppKitHorizontalScrollbar_mac.mm)

`DenseStrips.sgp` の単独起動では、英語2×と日本語1×の両方で横矢印が704 tick、上下矢印が19 pt移動し、逆方向の矢印とHomeで初期位置に戻った。Endは英語で横3,552 tick・上下158 pt、日本語で横5,216 tick・上下301 ptだった。2文書を重ねてアクティブなDenseStripsを操作した場合は、横3,552 tick・上下135 ptまで進み、各バーをフォーカスした状態で初期位置へ戻せた。同じ2文書の条件で、先行候補と共有方式の矢印とページ送りも同じ値だった。すべての操作後に入力Projectのファイルを照合した。[英語の単独起動](../../local/juce-retirement-dec01/appkit-native-timeline-document-rails-proof.7bwYur/keyboard-isolated-en2/document-rails.json) · [日本語の単独起動](../../local/juce-retirement-dec01/appkit-native-timeline-document-rails-proof.7bwYur/keyboard-isolated-ja1/document-rails.json) · [2文書](../../local/juce-retirement-dec01/appkit-native-timeline-document-rails-proof.7bwYur/keyboard-two-docs-en2/document-rails.json) · [先行候補](../../local/juce-retirement-dec01/appkit-native-timeline-document-rails-proof.7bwYur/prior-outer-verified-en2/document-rails.json) · [共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-document-rails-proof.7bwYur/candidate-shared-verified-en2/document-rails.json)

最初の候補 `23b60571…` では、2軸が動く状態で横バーをフォーカスしてEndを押すと、上下位置だけが135 ptへ移った。キーをAppKit窓の最初の応答先へ渡してから既存の配信経路へ進めるよう接続し、両軸を個別に操作できることを候補 `d9b4003e…` で確認した。[修正前のフォーカス](../../local/juce-retirement-dec01/appkit-native-timeline-document-rails-proof.7bwYur/candidate-outer-focused-en2/horizontal.key-focus.log) · [修正後のフォーカス](../../local/juce-retirement-dec01/appkit-native-timeline-document-rails-proof.7bwYur/keyboard-two-docs-en2/horizontal.key-focus.log)

Sequence内のピッチバーは独立・共有方式とも矢印で57→58→57、つまみで57→87.495となった。Mute内のバーは0→1→0だった。開始・移動・復元の各画像で上下矢印の濃色部分をそれぞれ64画素確認した。[独立方式](../../local/juce-retirement-dec01/appkit-native-timeline-document-rails-proof.7bwYur/keyboard-tracks-en2/workspace-rails.json) · [共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-document-rails-proof.7bwYur/keyboard-tracks-shared-en2/workspace-rails.json) · [矢印の画素](../../local/juce-retirement-dec01/appkit-native-timeline-document-rails-proof.7bwYur/keyboard-rail-pixels.log)

署名済みarm64実行ファイルのSHA-256は `d9b4003e07356868635729783e6fa6117ec5096f99db3d6234323da333073597`、ZIPは `5c2f95be52e8ce28c821c56df1d725e5b391b84d5c7f03664c6244d35eed4746`。標準160件、比較159件のCTest、展開後の署名と再リンクしたコードの一致を確認した。静的リンクには `juce_graphics` の18入力と `juce_gui_basics` の5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-scrollbar-keys-signed.nATAjR/)

同じ署名済み候補を `Vertical Integration.pro` で先行と横・縦各2回、計8試行照合した。候補の各試行ではスクロール24回、ズーム14回が画面に反映した。先行の横1試行では19回と13回が計測窓内に反映した。全試行で48 kHz再生は自然終了し、ルーティング欠落・外部callback欠落・レンダー期限超過は各0件だった。横スクロールの画面反映p95は、先行で全操作が反映した試行の44.363 msに対し候補は56.143〜58.087 msだった。横ズームのp95は先行44.490〜48.058 ms、候補58.252〜64.019 ms。上下バーの範囲と配置が同じ場合に再描画を抑えた候補で再計測する。[今回の採取資料](../../local/juce-retirement-dec01/appkit-native-timeline-document-rails-proof.7bwYur/timing/comparison.json)

候補268ファイルと検証資料1,898ファイルをCT2000X8へ保管した。[保管台帳](../../local/external-storage/juce-retirement-native-timeline-document-rails-2026-12-06.tsv)

## Clock／Measureとトラック見出し幅

候補 `80fa7fd9…` で独立方式のClock／Measureの切替と見出し幅の入力をAppKitへ移した。日英で両方の表示、Clockだけの表示、最後の表示を維持する動作、Measureへの復帰を照合した。英語2×で同じ6状態・2ボタンの領域は各1,088画素が全画素一致した。ネイティブチェック欄のAX範囲は横へ1 pt移動した。見出し幅は日英ともドラッグで86→131 pt、Escで86 ptへ戻り、次のドラッグを離すと126 ptになった。先行・共有・独立方式の操作で作業コピーのSGPは全バイト一致した。[切替の画素とAX](../../local/juce-retirement-dec01/appkit-native-timeline-ruler-controls-proof.Euq6zw/ruler-pixels-en2.log) · [英語の幅](../../local/juce-retirement-dec01/appkit-native-timeline-ruler-controls-proof.Euq6zw/native-rulers-en2/divider-values.json) · [日本語の幅](../../local/juce-retirement-dec01/appkit-native-timeline-ruler-controls-proof.Euq6zw/native-rulers-ja1/divider-values.json)

共用のAppKitバーでは、範囲・配置・クリップが同じときに再描画を省いた。日本語1×の単独WaveとDLS Wave Pool、親の横・上下バー、共有・独立方式のSequenceとMuteでスクロールを再試験した。先行 `d9b4003e…` との統合素材の横2試行では、スクロールの画面反映p95が50.989〜61.632 msから41.060〜49.910 msになった。横4試行のスクロール各24回とズーム各14回が反映し、全8試行で48 kHzの音声欠落は0件だった。縦は先行1試行で22回、候補1試行で19回の反映を計測した。縦の操作列を同条件で再試験する。[DLS Wave Pool](../../local/juce-retirement-dec01/appkit-native-timeline-ruler-controls-proof.Euq6zw/regression/dls-pool-ja1/) · [親バー](../../local/juce-retirement-dec01/appkit-native-timeline-ruler-controls-proof.Euq6zw/parent-rails-en2/document-rails.json) · [8試行の集計](../../local/juce-retirement-dec01/appkit-native-timeline-ruler-controls-proof.Euq6zw/timing/comparison.json)

署名済みarm64実行ファイルのSHA-256は `80fa7fd9ce55a60bb55c730dd864e96e4071d7fcf4f33852f38fe6fc0eab5416`、ZIPは `885908920354f0c854f78d66ab311320d15ae8aeb89fb390f43e496aef56d04d`。標準160件、比較159件のCTest、展開後の署名と再リンクした実行コードの一致を確認した。Ninjaの依存台帳から取得できたのは描画143単位のうち72単位だったため、実際のコンパイルフラグで全143単位の依存規則を生成し、JUCEヘッダーを参照する単位が0件であることを確認した。[全単位の監査](../../local/juce-retirement-dec01/appkit-native-timeline-ruler-controls-signed.CAy55t/linkage/compiler-dependencies-summary.json)

同じ2候補で縦Timelineを1回ずつ追加計測した。スクロール24回とズーム14回は両試行で反映した。スクロールの画面反映p95は先行41.081 msと候補43.119 msで、48 kHz音声のルーティング・外部callback・期限超過の欠落は各0件だった。[縦の追加計測](../../local/juce-retirement-dec01/appkit-native-timeline-ruler-controls-proof.Euq6zw/timing/vertical-retest.json)

候補271ファイルと検証資料1,623ファイルをCT2000X8へ保管した。[保管台帳](../../local/external-storage/juce-retirement-native-timeline-ruler-controls-2026-12-06.tsv)

## ルーラーの時間範囲

候補 `1b4b38f9…` で、独立方式の横Timelineのルーラーがクリック、範囲ドラッグ、Shiftクリックによる延長、右クリックメニューとホイールをAppKitで受け付けるようにした。日英の独立方式と英語の共有方式を照合した。英語2×のルーラーの比較領域は4状態で各89,600画素が先行候補と全画素一致した。[画素比較](../../local/juce-retirement-dec01/appkit-native-timeline-ruler-range-proof.7fgIoC/ruler-range-pixels.log)

`DenseStrips.sgp` の選択範囲から3,264〜12,480 tickに192 tick間隔で49個のPlay Markerを作成した。保存SGPは先行候補と全バイト一致し、Undo／Redoと別起動での重複防止も確認した。横・縦の計4試行で各24回のスクロールと14回のズームが反映し、48 kHz音声の欠落は0件だった。Sequence内のピッチバーとMuteも再試験した。[MarkerのRIFF検査](../../local/juce-retirement-dec01/appkit-native-timeline-ruler-range-proof.7fgIoC/marker-riff.log) · [別起動](../../local/juce-retirement-dec01/appkit-native-timeline-ruler-range-proof.7fgIoC/range-reopened-en2/) · [再生中の計時](../../local/juce-retirement-dec01/appkit-native-timeline-ruler-range-proof.7fgIoC/timing/comparison.json) · [SequenceとMute](../../local/juce-retirement-dec01/appkit-native-timeline-ruler-range-proof.7fgIoC/sequence-rail-pixels.log)

署名済みarm64実行ファイルのSHA-256は `1b4b38f919f316cf78471f1762ab50e71f2e8bed74da4eaf35d0ded47e86fb20`。標準160件、比較159件のCTest、再リンクした実行コードの一致と、描画143単位のJUCEヘッダー参照0件を確認した。候補270ファイルと検証資料781ファイルをCT2000X8へ保管した。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-ruler-range-signed.JUnFVC/) · [保管台帳](../../local/external-storage/juce-retirement-native-timeline-ruler-range-2026-12-06.tsv)

## 左端のトラック選択

独立方式の横Timelineで、左端のトラック選択とルーラー全選択をAppKitの入力に接続した。押下元で選択・解除の方向を決め、ドラッグ中はポインターの位置から各トラックへ同じ操作を適用する。ホイールはポインター位置から横スクロール、Sequenceのピッチ、文書の上下移動を選ぶ。選択状態とReskia描画は従来のTimelineと共有する。[トラック選択の実装](../../apps/desktop/src/editors/Timeline.cpp) · [AppKitの入力](../../apps/desktop/src/appearance/AppKitEditorPointer_mac.mm)

最初の候補 `88c36313…` では、トラック選択後のフォーカス枠が先行より88画素増えた。AppKitがマウス押下時にビューへ先にフォーカスを割り当てる経路で、押下によるフォーカスを要求しない操作部の設定を反映した。修正候補 `94e898c4…` は英語2×の選択欄9状態で、各3,168画素とアクセシビリティ上の矩形が先行 `1b4b38f9…` と一致した。[修正前](../../local/juce-retirement-dec01/appkit-native-timeline-track-selectors-proof.IWaOXS/selector-pixels.log) · [修正後](../../local/juce-retirement-dec01/appkit-native-timeline-track-selectors-proof.IWaOXS/focus-selector-pixels.log)

`DenseStrips.sgp` の独立方式は英語2×・日本語1×、共有方式は英語2×で試験した。Tempo・TimeSig・Chordをドラッグすると選択は3件すべて有効になり、逆のドラッグですべて解除した。ルーラーはクリックで全選択と解除ができ、Sequence選択欄のホイール操作でピッチは57→56→57となった。いずれも作業コピーのファイルを全バイト保持した。入力SGPのSHA-256は `d46c63f98c6f44a86bb980f81c6dcdb5554fce8dc0fdab5eba82e8c1fbe3e7ef`。[英語](../../local/juce-retirement-dec01/appkit-native-timeline-track-selectors-proof.IWaOXS/focus-native-select-en2/selector-results.json) · [日本語](../../local/juce-retirement-dec01/appkit-native-timeline-track-selectors-proof.IWaOXS/focus-native-select-ja1/selector-results.json) · [共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-track-selectors-proof.IWaOXS/focus-shared-select-en2/selector-results.json)

Sequenceの矢印は57→58→57、つまみは57→87.495。Muteの矢印は0→1→0、つまみは0→10→0だった。両方式で先行とAX位置・値が一致し、矢印操作の初期・移動・復元の各状態はSequenceで各10,560画素、Muteで各3,072画素が全画素一致した。[先行の値と矩形](../../local/juce-retirement-dec01/appkit-native-timeline-track-selectors-proof.IWaOXS/copied-prior-rails-en2/workspace-rails.json) · [各状態の画素比較](../../local/juce-retirement-dec01/appkit-native-timeline-track-selectors-proof.IWaOXS/focus-rail-comparison.log)

共用入力の回帰として、独立Pattern文書でVariation 1の解除、Variation 2の単独選択と保存STPの全バイト保持を確認した。`Vertical Integration.pro` の横縦各2試行はスクロール24回とズーム14回がすべて反映し、48 kHzの外部callback欠落・ルーティング欠落・レンダー期限超過は各0件だった。画面反映p95は、先行から候補へ横スクロール56.264→49.720 ms、横ズーム50.830→64.031 ms、縦スクロール41.330→42.132 ms、縦ズーム47.826→47.166 msだった。横ズームの専用面描画p95は5.404→5.216 ms、提示後から可視反映までのp95は27.487→42.362 msだった。統合候補で試行差を再計測する。[Patternの操作と保存](../../local/juce-retirement-dec01/appkit-native-timeline-track-selectors-proof.IWaOXS/focus-pattern-palette-en2/) · [4試行の集計](../../local/juce-retirement-dec01/appkit-native-timeline-track-selectors-proof.IWaOXS/timing/comparison.json)

署名済みarm64実行ファイルのSHA-256は `94e898c42d91e9e876d3289ceec2b552577c39b2a223b4e2b9e16a1033108d41`、ZIPは `20b6944335926b447b506eec5231d0f0545dfbf4fbd6e1bcfebb3a0c1bfbae69`。標準160件・比較159件のCTestが通過した。署名と、再リンク後の実行コードの一致を確認した。描画143単位のJUCEヘッダー参照と、アプリ側74単位のJUCE描画・文字・画像への直接参照は各0件。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-track-selector-focus-signed.LlACEX/)

候補277ファイル、修正前候補278ファイル、検証資料1,526ファイルをCT2000X8に保管した。通常ファイルのハッシュとモード、シンボリックリンクの参照先、候補の署名を照合し、採取時のパスから保管先へたどれるようにした。[保管台帳](../../local/external-storage/juce-retirement-native-timeline-track-selectors-2026-12-06.tsv)

## トラックとCCの開閉

独立方式の横Timelineで、Sequence・Sequence CC・内蔵Patternと各CCレーン・Mute・Waveの開閉ボタンをAppKitの入力に接続した。既存の開閉コマンド、表示範囲とReskiaの描画を使う。ボタンのAXに開閉状態と有効性を同期し、マウス解放、AXPressと既存のキー操作から開閉できる。[共用ボタン](../../apps/desktop/src/appearance/ProducerLook.cpp#L1944) · [Timelineの配置](../../apps/desktop/src/editors/Timeline.cpp#L13237)

`DenseStrips.sgp` のSequence・Mute・Patternを英語2×と日本語1×の独立方式、英語2×の共有方式で試験した。日本語の狭い表示ではトラック上下バーを使ってMuteを表示した。英語2×で押下中・開閉・復元のボタン領域を同じ方式の先行 `94e898c4…` と比べ、SequenceとPatternは各1,088画素、Muteは各1,152画素が一致した。SequenceはAXでフォーカスし、Spaceで閉じ、Returnで開いた。Patternの開閉は保存・Undo／Redoと別起動を確認し、保存SGPは先行と全バイト一致した。SHA-256は `3a6a23f2e9c1d4bd86b2d139298190e032e355771878e794a73bb294dca38a37`。[独立方式の画素](../../local/juce-retirement-dec01/appkit-native-timeline-disclosures-proof.xlAy3r/disclosure-pixels.log) · [共有方式の画素](../../local/juce-retirement-dec01/appkit-native-timeline-disclosures-proof.xlAy3r/same-host-disclosure-pixels.log) · [日本語](../../local/juce-retirement-dec01/appkit-native-timeline-disclosures-proof.xlAy3r/dense-native-scrolled-ja1/) · [キー](../../local/juce-retirement-dec01/appkit-native-timeline-disclosures-proof.xlAy3r/keyboard-native-en2/) · [別起動](../../local/juce-retirement-dec01/appkit-native-timeline-disclosures-proof.xlAy3r/pattern-reopen-en2/)

`Meter Groups.sgp` のSequence CCと `Layer Study.pro` のWave Part 1は、英語2×で押下、展開、AXPressによる復元を確認した。先行と矩形が一致し、ボタンの各1,088画素が一致した。`CC Study.pro` の `Single.sgp` では下段のPattern CCから閉じると、残った上段の展開ボタンへフォーカスが移った。保存とUndo／Redoを照合し、保存SGPは先行と全バイト一致した。SHA-256は `c1a01371677f53e9ac9b935b7c187c188aa14ee621d0d72cb4fe48151337f27e`。[Sequence CC](../../local/juce-retirement-dec01/appkit-native-timeline-disclosures-proof.xlAy3r/cc-native-en2/disclosure-results.json) · [Wave Part](../../local/juce-retirement-dec01/appkit-native-timeline-disclosures-proof.xlAy3r/wave-project-en2/disclosure-results.json) · [Pattern CCのフォーカス](../../local/juce-retirement-dec01/appkit-native-timeline-disclosures-proof.xlAy3r/pattern-cc-native-en2/pattern-cc-focus.log)

署名済みarm64実行ファイルのSHA-256は `f8a2e9af98241cff035649ca7cbfdaf82b563cdc651149a528dc0c8a85157e16`、ZIPは `234ac09cee5851616de0b9ae1a6e5ea37e4f9e458b7f2c4c8077abd44caf04b9`。標準160件と比較159件のCTest、展開後の署名、監査用の再リンクと実行コードの一致を確認した。描画143単位のJUCEヘッダー参照とアプリ側74単位のJUCE描画・文字・画像への直接参照は各0件。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-disclosures-signed.cfC61g/)

`Vertical Integration.pro` の4試行では、各24回のスクロールと14回のズームがすべて反映した。48 kHzの外部callback・ルーティング欠落とレンダー期限超過は各0件。画面反映p95は先行から候補へ、横スクロール43.641→45.527 ms、横ズーム46.668→47.910 ms、縦スクロール45.416→44.162 ms、縦ズーム54.533→53.556 msだった。横ズームの専用面描画p95は4.604→4.584 msだった。[4試行の集計](../../local/juce-retirement-dec01/appkit-native-timeline-disclosures-proof.xlAy3r/timing/comparison.json)

候補278ファイルと検証資料1,373ファイルをCT2000X8に保管し、通常ファイルのハッシュとモード、リンクの参照先と展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-timeline-disclosures-2026-12-06.tsv)

## Sequenceのピッチバー

独立方式の横Sequenceで、ピッチバーの矢印・つまみ・ホイール・キーをAppKitへ接続した。ピッチ範囲と編集コマンドは既存のTimelineモデルを使い、矢印の押下時の1ステップ、ドラッグでの小数位置、マウス操作前のフォーカスを保持する。初回候補ではピッチの更新後もAppKitの範囲値が古いままだったため、編集モデルの範囲・位置の変更をAppKitのつまみとAXへ直接反映した。[AppKitのバー](../../apps/desktop/src/appearance/AppKitHorizontalScrollbar_mac.mm) · [編集モデルとの接続](../../apps/desktop/src/appearance/ProducerLook.cpp) · [初回候補](../../local/juce-retirement-dec01/appkit-native-timeline-pitch-bar-signed.tkqqay/)

`DenseStrips.sgp` の独立方式では英語2×・日本語1×とも矢印キー57→58→57、バー中央のホイール57→56→57を確認した。英語2×の2文書では矢印57→58→57、つまみ57→87.495を先行と照合した。先行のAXは小数第3位までで、新候補は87.4950495…を返す。位置と初期・矢印後・復元の各10,560画素が一致した。共有方式、Muteの矢印とつまみ、トラック選択と親バーの両軸・キーも再試験した。作業コピーのファイルは全バイト保持した。[英語の入力](../../local/juce-retirement-dec01/appkit-native-timeline-pitch-bar-proof.fjgvxL/range-pitch-en2/) · [日本語の入力](../../local/juce-retirement-dec01/appkit-native-timeline-pitch-bar-proof.fjgvxL/range-pitch-ja1/) · [画素比較](../../local/juce-retirement-dec01/appkit-native-timeline-pitch-bar-proof.fjgvxL/range-rail-comparison.log) · [親バー](../../local/juce-retirement-dec01/appkit-native-timeline-pitch-bar-proof.fjgvxL/range-parent-en2/document-rails.json)

署名済みarm64実行ファイルのSHA-256は `be6ac0eb0e59c51bd4908275550533a7be418a14dbe79f6a3d7e4dfde946c58a`、ZIPは `9ac53f8dd87ae3b876999ecf41c85899b236e25bbf2373bc5fe764baf43b5faa`。標準160件・比較159件のCTestと、展開後の署名を確認した。描画143単位のJUCEヘッダー参照は0件で、実行コードは監査用の再リンクと一致した。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-pitch-bar-range-signed.iQzwT3/)

`Vertical Integration.pro` の4試行で、スクロールは各24回、横ズームは各14回が計測窓内に反映した。縦ズームは先行14回、候補13回が反映し、候補では専用面の描画を14回記録した。画面反映p95は先行から候補へ、横スクロール52.196→39.911 ms、横ズーム69.445→51.667 ms、縦スクロール41.235→42.208 ms、縦ズーム46.861→115.372 msだった。48 kHzの外部callback・ルーティング欠落とレンダー期限超過は各0件。縦ズームは同じ操作列で再計測する。[4試行の集計](../../local/juce-retirement-dec01/appkit-native-timeline-pitch-bar-proof.fjgvxL/timing/comparison.json)

候補278ファイル、初回候補257ファイル、検証資料1,298ファイルをCT2000X8に保管した。通常ファイルのハッシュとモード、リンクの参照先と展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-timeline-pitch-bar-2026-12-06.tsv)

## MuteとWaveのトラック内バー

独立方式の横Timelineで、MuteとWaveレイヤーのバーをピッチバーと同じAppKit入力に接続した。Muteでは6 ptの最小つまみと、押下時にTimelineへフォーカスを戻す操作を保持した。Waveレイヤーのつまみの中間位置は、先行と同じく0.5 ptを偶数側へ丸める。ピッチバーでは表示される長さが64 ptのときのつまみの描画も先行に合わせた。[AppKitのバー](../../apps/desktop/src/appearance/AppKitHorizontalScrollbar_mac.mm) · [Timelineの配置](../../apps/desktop/src/editors/Timeline.cpp)

`DenseStrips.sgp` のMuteは、バーの高さ48 ptで矢印0→1→0、つまみ0→10→0を確認した。先行とAX矩形が一致し、初期・矢印後・復元でMuteの各3,072画素と、Sequenceピッチの各10,560画素が一致した。共有方式も再試験した。日本語1×ではピッチバーを64 ptに切り抜き、ピッチバー移行前の開閉候補と1,024画素が一致した。[Muteの値](../../local/juce-retirement-dec01/appkit-native-timeline-track-bars-proof.95p9g7/rounded-rails-en2/workspace-rails.json) · [MuteとSequenceの画素](../../local/juce-retirement-dec01/appkit-native-timeline-track-bars-proof.95p9g7/rounded-mute-pitch-pixels.log) · [64 ptの画素](../../local/juce-retirement-dec01/appkit-native-timeline-track-bars-proof.95p9g7/rounded-short-and-initial-pixels.log)

`Layer Study.pro` ではWave Part 1に空レイヤーを2行挿入した。バーの矢印は0→1→0、つまみは0→2、ホイールは2→1→2だった。英語2×の6状態で位置と各12,288画素が先行と一致した。保存SGPも先行と全バイト一致し、SHA-256は `9a435d69870f7121bd7e666c844e88b063ea023ed1da7ee96fc4506b51e90dca`。スクロール後も保存SGPと他の作業ファイルを保持した。[Waveの位置と操作値](../../local/juce-retirement-dec01/appkit-native-timeline-track-bars-proof.95p9g7/wave-rounded-en2/wave-layer-rail.json) · [Waveの画素](../../local/juce-retirement-dec01/appkit-native-timeline-track-bars-proof.95p9g7/wave-rounded-pixel-comparison.log)

日本語1×で初回サーフェス作成失敗を再現し、復旧後のホイール操作前後と復元の各2,640画素が通常候補と一致した。英語2×では2×→1×→2×の倍率往復中にサーフェス作成失敗を再現し、復旧後にホイールと上下キーで値を移動・復元した。[初回の復旧](../../local/juce-retirement-dec01/appkit-native-timeline-track-bars-proof.95p9g7/rounded-initial-ja1/) · [倍率変更後の復旧](../../local/juce-retirement-dec01/appkit-native-timeline-track-bars-proof.95p9g7/rounded-resize-en2/)

署名済みarm64実行ファイルのSHA-256は `45fa51e50bc1a95b4bbe9a338c37557ba38d6c0143e5771e3d228e3ee5507bf5`、ZIPは `389ed2d89476c96a1aa7cb0cbdc49f0111e5a00d02a9c29903a9704df89f1030`。標準160件・比較159件のCTest、展開後の署名と再リンクした実行コードの一致を確認した。描画143単位のJUCEヘッダー参照とアプリ側74単位のJUCE描画・文字・画像への直接参照は各0件。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-track-bars-rounded-signed.xP181A/)

`Vertical Integration.pro` の4試行では、各24回のスクロールと14回のズームが計測窓内に反映した。画面反映p95は先行から候補へ、横スクロール48.577→47.584 ms、横ズーム52.593→64.431 ms、縦スクロール51.424→43.578 ms、縦ズーム62.089→56.062 msだった。48 kHzの外部callback・ルーティング欠落とレンダー期限超過は各0件だった。[4試行の集計](../../local/juce-retirement-dec01/appkit-native-timeline-track-bars-proof.95p9g7/timing/comparison.json)

候補278ファイル、丸め修正前の候補278ファイル、検証資料1,532ファイルをCT2000X8に保管した。通常ファイルのハッシュとモード、リンクの参照先と展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-timeline-track-bars-2026-12-06.tsv)

## ピアノロールとCCの高さ境界

独立方式の横Timelineで、Sequenceと内蔵Patternのピアノロール・CCの高さ境界をAppKitのドラッグと上下リサイズカーソルに接続した。ドラッグの開始位置から画面座標の差を求め、既存の高さ制約とトラックの再配置に渡す。高さの状態と描画はTimelineとReskiaが扱う。[高さ境界の実装](../../apps/desktop/src/editors/Timeline.cpp#L1008) · [AppKitのポインターとカーソル](../../apps/desktop/src/appearance/AppKitEditorPointer_mac.mm)

英語2×で `DenseStrips.sgp` のSequence、`Meter Groups.sgp` のSequence CC、`CC Study.pro` の `Single.sgp` のピアノロールとPBend境界を照合した。各境界を押下位置から12 pt、24 ptと動かし、逆のドラッグで初期の矩形に戻した。各境界の初期・押下中・解放・復元の16状態で、各12,000画素が先行候補 `45fa51e5…` と一致した。日本語1×のSequenceと英語2×の共有方式も同じ量の移動と復元を確認した。各試行の作業コピーは全バイト保持した。[位置と画素](../../local/juce-retirement-dec01/appkit-native-timeline-height-dividers-proof.LIE9ZJ/divider-pixel-comparison.log) · [日本語](../../local/juce-retirement-dec01/appkit-native-timeline-height-dividers-proof.LIE9ZJ/dense-native-ja1/height-dividers.json) · [共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-height-dividers-proof.LIE9ZJ/dense-shared-en2/height-dividers.json)

署名済みarm64実行ファイルのSHA-256は `a6e416bde7ec434ade4e42c259b6c1cfd7dacb316f93aac5136f4735dcb65983`、ZIPは `2b20020948c1193f064447712b10d490cb048e22332aa62936ff47d74709e52b`。標準160件と比較159件のCTest、展開後の署名と再リンクした実行コードの一致を確認した。描画143単位のJUCEヘッダー参照、アプリ側74単位のJUCE描画・文字・画像への直接参照は各0件。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-height-dividers-signed.gl5zHD/)

`Vertical Integration.pro` の各試行でスクロール24回とズーム14回がすべて反映し、48 kHzの外部callback・ルーティング欠落とレンダー期限超過は各0件だった。画面反映p95は先行から候補へ、横スクロール42.846→43.538 ms、横ズーム54.222→52.976 ms、縦スクロール41.716→39.801 ms、縦ズーム41.511→40.646 msだった。[4試行の集計](../../local/juce-retirement-dec01/appkit-native-timeline-height-dividers-proof.LIE9ZJ/timing/comparison.json)

候補279ファイルと検証資料1,044ファイルをCT2000X8に保管し、通常ファイルのハッシュとモード、リンクの参照先、展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-timeline-height-dividers-2026-12-06.tsv)

## 楽器欄とBand actions

独立方式のSequenceと内蔵Patternの楽器欄・Band actionsを、横TimelineのAppKit入力へ接続した。ボタンを放すと音色メニューまたはBandの操作一覧を開き、Esc後に押したボタンへフォーカスが戻る。表示中の楽器と有効状態は、カーソルや再生位置が更新されるたびに既存の判定結果をAppKitへ同期する。初回候補 `6e6ac1c7…` ではBand時刻へ移動してもAX欄が「No Instrument」のまま残った。既存の表示更新と同時に同期する修正で解消した。[実装](../../apps/desktop/src/editors/Timeline.cpp#L1313) · [初回の再現](../../local/juce-retirement-dec01/appkit-native-timeline-instrument-buttons-proof.hYoBzu/patch-native-en2/parent-cursor.ax)

英語2×の `Band Study.pro` ではPChannel 1のGMとOther DLS一覧を開き、Organの下位一覧からEscで戻った。改めてOrgan 2を選び、Undo／Redo、保存と別起動を確認した。保存SGPのSHA-256は先行候補 `a6e416bd…` と同じ `c092fd97956401843cb3b10648522762fcdfe229470543c9c8c7d6595c974e67`。メニューと下位一覧の4状態は位置と全画素が一致した。日本語1×でBand actionsからBand Designerを開き、共有方式で音色の保存と別起動も照合した。[画素とフォーカス](../../local/juce-retirement-dec01/appkit-native-timeline-instrument-buttons-proof.hYoBzu/comparisons/results.log) · [音色変更](../../local/juce-retirement-dec01/appkit-native-timeline-instrument-buttons-proof.hYoBzu/patch-fixed-en2/) · [日本語のBand actions](../../local/juce-retirement-dec01/appkit-native-timeline-instrument-buttons-proof.hYoBzu/actions-fixed-ja1/) · [共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-instrument-buttons-proof.hYoBzu/patch-shared-en2/)

`CC Study.pro` の内蔵Patternでは日英と共有方式で、Band actionsのクリック、Space、右クリック、取消し後のフォーカスを確認した。英語2×の楽器欄とBand actionsは初期・取消し後の各3,456画素、メニューは59,920画素が先行と一致した。作業コピーのファイルも全バイト保持した。[英語](../../local/juce-retirement-dec01/appkit-native-timeline-instrument-buttons-proof.hYoBzu/pattern-fixed-en2/) · [日本語](../../local/juce-retirement-dec01/appkit-native-timeline-instrument-buttons-proof.hYoBzu/pattern-fixed-ja1/) · [共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-instrument-buttons-proof.hYoBzu/pattern-shared-en2/)

Organ 2を保存した両候補から範囲WAV 192,000フレームを書き出し、全バイト一致を確認した。別起動の48 kHz Core Audioは両方で非ゼロ130,779フレームを生成し、自然終了後は無音だった。外部callback・ルーティング欠落とレンダー期限超過は各0件だった。[WAVとCore Audioの集計](../../local/juce-retirement-dec01/appkit-native-timeline-instrument-buttons-proof.hYoBzu/instrument-audio/report.json)

署名済みarm64実行ファイルのSHA-256は `1c563e79cc4bdf8a5ac82e330a23418730575c1c2cab62aabf76c89a155889fb`、ZIPは `7768d0d9d6c52311e1cffb859f8383fe289c9f58bf1f05dc03d3e4c73d35606b`。標準160件と比較159件のCTest、展開後の署名と再リンクした実行コードを照合した。描画143単位のJUCEヘッダー参照、アプリ側74単位のJUCE描画・文字・画像への直接参照は各0件。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-instrument-state-signed.tBK8Cn/) · [保管台帳](../../local/external-storage/juce-retirement-native-timeline-instrument-buttons-2026-12-06.tsv)

## 鍵盤とWaveレイヤーのズーム

独立方式のSequenceと内蔵Patternの鍵盤ズーム、Waveレイヤーの高さズームを楽器欄と同じAppKit入力に接続した。ズーム幅と再配置は従来のTimeline処理を使う。初回候補 `b4716917…` ではSequenceの縮小からポインターを外したあとも縮小ボタンの703画素にホバーの色が残った。押下範囲とAppKitのホバー状態を分け、押下状態をドラッグと解放に応じて更新した。[ズームの実装](../../apps/desktop/src/editors/Timeline.cpp#L1364) · [AppKitの押下状態](../../apps/desktop/src/appearance/AppKitEditorPointer_mac.mm) · [初回候補の保管](../../local/external-storage/juce-retirement-native-timeline-track-zoom-prehover-2026-12-06.tsv)

英語2×の独立方式で `DenseStrips.sgp`、`CC Study.pro` の `Single.sgp`、`Layer Study.pro` の `Layer Host.sgp` を使った。通常・押下・範囲外解放による取消し・拡大・縮小後の5状態で、ズームボタンの各2,048画素は先行 `1c563e79…` と一致した。押下を除く4状態で鍵盤・Waveレイヤーの比較領域も全画素一致した。Waveレイヤーの高さは40→41→40 ptだった。日本語1×のSequence、共有方式、内蔵PatternのBand actionsのSpace・右クリック・取消しも再試験した。共有方式で両候補の初期比較領域が描かれていない試行があり、最初に鍵盤へ入力して表示された状態で画素を揃えた。各試行の作業ファイルは保持した。[4条件の画素差](../../local/juce-retirement-dec01/appkit-native-timeline-track-zoom-proof.znxnal/zoom-final-pixel-comparison.log) · [Waveレイヤーの高さ](../../local/juce-retirement-dec01/appkit-native-timeline-track-zoom-proof.znxnal/wave-hover-en2/zoom-result.json) · [Band actionsの再試験](../../local/juce-retirement-dec01/appkit-native-timeline-track-zoom-proof.znxnal/pattern-band-retest-en2/)

署名済みarm64実行ファイルのSHA-256は `4d16454cce08e72a895c1d73ead6d4b98f954333632260b811d901c739f18d10`、ZIPは `56658be09d699d0676b7bcf6b33803566a0db316be24073e83a94621abc11bd0`。標準160件と比較159件のCTest、展開後の署名と再リンクした実行コードの一致を照合した。描画143単位のJUCEヘッダー参照と、アプリ側74単位のJUCE描画・文字・画像への直接参照は各0件。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-track-zoom-hover-signed.IbPXNk/)

## Sequenceのパート見出し

独立方式のSequence見出しをAppKit入力に接続した。解放でパートを選び、左のダブルクリックでは同じ選択の後に既存の開閉処理を呼ぶ。描画はReskia面で行い、押下中はAppKitのフォーカスを描画に渡す。[見出しの実装](../../apps/desktop/src/editors/Timeline.cpp)

`DenseStrips.sgp` でPart 1からPart 2を選択し、ダブルクリックで展開・折りたたみ、Part 1へ戻した。押下中の選択値、確定後の切替、展開・折りたたみの各状態を先行候補 `1c563e79…` と照合した。英語2×の6状態で見出しの位置が一致し、展開時3,808画素、ほかの5状態は各6,336画素が先行と一致した。日本語1×ではPart 1を折りたたんで狭い画面からPart 2を操作し、共有方式でも一連の操作を確認した。各試行の作業ファイルは保持した。[画素と矩形](../../local/juce-retirement-dec01/appkit-native-timeline-track-headers-proof.kSB4yT/header-pixel-comparison.log) · [日本語1×](../../local/juce-retirement-dec01/appkit-native-timeline-track-headers-proof.kSB4yT/sequence-header-candidate-narrow-ja1/) · [共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-track-headers-proof.kSB4yT/sequence-header-shared-en2/)

署名済みarm64実行ファイルのSHA-256は `873c297f6063efa9d20533a1fd370319b73233515f7f727c2701b84a0b31d841`、ZIPは `43cb1aede1e4363eac710b0500d18ce1974a7e50582488fdc95cfd1d0e72eb27`。標準160件と比較159件のCTest、展開後の署名と再リンクした実行コードの一致を照合した。描画143単位のJUCEヘッダー参照と、アプリ側74単位のJUCE描画・文字・画像への直接参照は各0件。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-sequence-headers-signed.IUCd87/)

`873c297f…` はズーム修正も含む。 `Vertical Integration.pro` で先行 `1c563e79…` と横縦それぞれを比較した。4試行ともスクロール24回とズーム14回がすべて反映し、48 kHzで非ゼロ1,117,907フレーム、外部callbackとルーティングの欠落およびレンダー期限超過は各0件だった。入力から画面反映までのp95は先行から候補へ、横スクロール42.913→42.894 ms、横ズーム51.453→56.541 ms、縦スクロール42.889→47.390 ms、縦ズーム43.093→45.442 msだった。[横縦4試行の計時](../../local/juce-retirement-dec01/appkit-native-timeline-track-zoom-proof.znxnal/timing/comparison.json)

ズームと見出しの署名候補各278ファイル、検証資料1,497件と260件をCT2000X8に保管した。通常ファイルのハッシュ、モード、リンク先、展開候補の署名を照合した。[ズームの保管台帳](../../local/external-storage/juce-retirement-native-timeline-track-zoom-2026-12-06.tsv) · [見出しの保管台帳](../../local/external-storage/juce-retirement-native-timeline-sequence-headers-2026-12-06.tsv)

## Waveレイヤー見出し

独立方式のWaveレイヤー見出しで、選択と右クリックのメニューをAppKitへ接続した。レイヤー間の上下端は従来どおりトラック本体の入力範囲とした。メニューの取消しでは操作したレイヤーへフォーカスを戻す。[Waveレイヤー見出しの実装](../../apps/desktop/src/editors/Timeline.cpp)

`Layer Study.pro` でレイヤーbを選択し、空のレイヤーaの右クリックから「Insert Layer」と無効な「Delete Layer(s)」を確認した。Esc後のフォーカスは先行候補 `873c297f…` と一致した。右クリックを座標だけで送った初回試行では、取消し後のホバーに英語2×で1,556画素の差があった。メニューを開く前とEsc後にポインター位置を揃えて再試験し、日英で見出しの4状態とメニューが先行と全画素一致した。[日英の画素、フォーカスと保存](../../local/juce-retirement-dec01/appkit-native-timeline-wave-layer-headers-proof.lz6Y2Y/wave-header-moved-comparison.log)

空レイヤー2行を追加した保存SGPのSHA-256は、日英とも先行と同じ `9a435d69870f7121bd7e666c844e88b063ea023ed1da7ee96fc4506b51e90dca`。バーの矢印0→1→0、つまみ0→2、ホイール2→1→2を再試験し、共有方式でも選択・取消し、挿入と保存を確認した。[バーの操作値](../../local/juce-retirement-dec01/appkit-native-timeline-wave-layer-headers-proof.lz6Y2Y/wave-layer-native-en2/wave-layer-rail.json) · [共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-wave-layer-headers-proof.lz6Y2Y/wave-layer-shared-en2/)

署名済みarm64実行ファイルのSHA-256は `314342835574b10991f5be5e4032e539da2a26af0ba4631488b4030a2d2dd886`、ZIPは `059987e638b929ac6f6d91885c6e7debfbc5be4b128d70b0bda1cf76ea670be1`。標準160件と比較159件のCTest、展開後の署名と再リンクした実行コードを照合した。描画143単位のJUCEヘッダー参照と、アプリ側74単位のJUCE描画・文字・画像への直接参照は各0件。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-wave-layer-headers-signed.rQ6TZ3/)

候補278ファイルと検証資料761ファイルをCT2000X8に保管し、ハッシュ、モード、リンク先と展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-timeline-wave-layer-headers-2026-12-06.tsv)

## 内蔵PatternとWaveのVariation

独立方式の内蔵PatternとWaveのVariationをAppKit入力に接続した。クリック回数と押下位置を既存の表示マスク処理へ渡し、単独表示の履歴を保持する。初回候補 `1ddc5753…` では日本語でAX値が英語だったため、既存の翻訳を使って「オン／オフ」を返すようにした。[Variationの実装](../../apps/desktop/src/editors/Timeline.cpp) · [初回候補の保管台帳](../../local/external-storage/juce-retirement-native-timeline-before-localization-2026-12-06.tsv)

`CC Study.pro` の内蔵PatternでVariation 2の単独表示、Undo／Redo、右クリックをEscで閉じた後のフォーカス、Shift＋F10からのDisableとUndoを確認した。`Layer Study.pro` ではVariation 1／2の単独・全表示と全解除を照合した。日本語1×の窓幅は900 pt。日英の履歴を含む保存SGP計22件は先行候補 `31434283…` と全バイト一致し、比較した6状態のVariation 1／2の画素も一致した。Waveはボタンの押下前と各撮影前にポインターを移動した。共有方式では初回候補の同じ操作を確認した。[保存SGP](../../local/juce-retirement-dec01/appkit-native-timeline-strip-variations-proof.OhjGeT/final-variation-saves.log) · [Patternの画素](../../local/juce-retirement-dec01/appkit-native-timeline-strip-variations-proof.OhjGeT/final-variation-pixels.log) · [Waveの日英の画素](../../local/juce-retirement-dec01/appkit-native-timeline-strip-variations-proof.OhjGeT/wave-variation-motion-comparison.log)

日英の機能試験に使った署名済みarm64実行ファイルのSHA-256は `83246e560683c3a196525b4a76c3da460cd7e1f07c8b3c108582c0643d6bbd2d`、ZIPは `aa2b7435cb9d25087361599ca06686079dd7aa974fcdc7c32a4cd446e48ea186`。標準160件と比較159件のCTest、展開後の署名と再リンクした実行コードの一致を照合した。描画143単位のJUCEヘッダー参照と、アプリ側74単位のJUCE描画・文字・画像への直接参照は各0件。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-timeline-actions-localized-signed.R91Sfk/)

同じVariation操作を含む候補 `1f525f86…` と先行 `31434283…` の保存データを別プロセスで開いた。0〜3,072 tickの範囲WAVはPatternが115,200フレーム、Waveが96,000フレームで、それぞれ先行と全バイト一致した。48 kHzの再演奏はパターン312,887、Wave106,464の非ゼロフレームを記録した。いずれも自然終了後は無音となり、外部callback欠落・ルーティング欠落・レンダー期限超過は各0件だった。[WAVとCore Audioの集計](../../local/juce-retirement-dec01/appkit-native-timeline-strip-variations-proof.OhjGeT/variation-audio/report.json)

候補278ファイルと検証資料1,556ファイルをCT2000X8に保管した。ハッシュ、モード、リンク先と展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-timeline-strip-variations-2026-12-06.tsv)

## Variation ChoicesとCompose Chords

独立方式のVariation ChoicesとSignpostsのCompose Chordsのボタンを、横Timelineの共用AppKit入力へ接続した。Compose Chordsの初回候補ではAX名が空だったため、先行と同じ翻訳名を明示した。候補 `1f525f86…` で、Variation Choicesの表を開いて⌘Wで横Timelineへ戻り、Compose ChordsのSeedシートをEscで閉じた。英語2×では通常・押下・復帰の3状態で位置と全画素が先行候補 `1ddc5753…` と一致した。Variation Choicesは日本語1×の900 pt、Compose Chordsは共有方式でも確認した。作業コピーのファイルは全バイト保持した。[画素と復帰後のフォーカス](../../local/juce-retirement-dec01/appkit-native-timeline-actions-proof.z832Jx/final-actions-pixels.log) · [日本語1×](../../local/juce-retirement-dec01/appkit-native-timeline-actions-proof.z832Jx/action-pattern-complete-ja1/) · [共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-actions-proof.z832Jx/action-compose-complete-shared-en2/)

同候補で横Timelineの本体から受け取る位置・ドラッグ量・修飾キーを内部の共通入力へ渡し、縦Timelineと共用するScript・Triggerの選択関数は修飾キーを直接受け取る。署名済みarm64実行ファイルのSHA-256は `1f525f8656413480e93afb26a5b2d82dff237fcb3baea50e7a7a938c692e4a20`、ZIPは `362f45d6ae505d5106fe168ed9f0a032e58d009ea40a2cb4a50a9fb0c2536c6a`。標準160件と比較159件のCTest、展開後の署名と再リンクした実行コードの一致を照合した。描画143単位のJUCEヘッダー参照と、アプリ側74単位のJUCE描画・文字・画像への直接参照は各0件。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-timeline-actions-final-signed.2Phol3/)

`Vertical Integration.pro` で同候補を先行 `31434283…` と比較した。横・縦の各24回のスクロールと14回のズームは全試行で反映し、48 kHzの音声欠落と期限超過は各0件だった。画面反映p95は先行から候補へ、横スクロール43.203→45.795 ms、横ズーム49.803→47.359 ms、縦スクロール44.076→44.525 ms、縦ズーム38.622→43.937 msだった。[横縦4試行の計時](../../local/juce-retirement-dec01/appkit-native-timeline-strip-variations-proof.OhjGeT/timing/comparison.json)

`Vertical References.pro` の縦TimelineではScriptの1件目を0→768 tickへ移動し、2件目の96 tickを保持した。選択したTriggerは23→791 tickへ移動し、同じ拍にある55 tickのTriggerを保持した。保存、2回のUndoによる元のSGPとの全バイト一致、Redo、別起動後の時刻と縦表示を確認した。[操作結果](../../local/juce-retirement-dec01/appkit-native-timeline-actions-proof.z832Jx/vertical-references-confirmed.driver.log) · [別起動の画面](../../local/juce-retirement-dec01/appkit-native-timeline-actions-proof.z832Jx/vertical-references-confirmed/reopened.png)

候補278ファイルと検証資料420ファイルをCT2000X8に保管した。ハッシュ、モード、リンク先と展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-timeline-actions-2026-12-06.tsv)

## MarkerとLyricのスコア入力

独立方式の横Timelineで、MarkerとLyricのスコア上のクリック、ドラッグ、右クリックをAppKitへ接続した。トラック本体の選択と時刻計算は既存の処理を通る。画面上の押下位置、ドラッグ開始からの距離、修飾キーを同じ入力へ変換し、Escで移動プレビューを取り消す。[スコア入力](../../apps/desktop/src/editors/Timeline.cpp) · [AppKitのポインター入力](../../apps/desktop/src/appearance/AppKitEditorPointer_mac.mm)

`Event Track Study.pro` でPlay Markerの4,224→4,992 tickと、歌詞「歌詞 A」の論理・物理位置3,840→4,608 tickをそれぞれ確認した。メニューの項目と有効状態、選択・プレビュー・取消し・Redoの4状態の画素が英語2×と日本語1×で先行 `1f525f86…` と一致した。日本語は900 ptの窓で対象行まで縦スクロールした。取消し・移動・Undo・Redoの保存SGPは先行と全バイト一致し、RIFFの独立検査では対象イベントだけが移動した。共有方式で同じ操作を再試験した。[日英の画素・SGP・RIFF](../../local/juce-retirement-dec01/appkit-native-timeline-cue-body-proof.APac7n/cue-body-comparison.log) · [共有方式のMarker](../../local/juce-retirement-dec01/appkit-native-timeline-cue-body-proof.APac7n/cue-marker-shared-en2-visible/) · [共有方式のLyric](../../local/juce-retirement-dec01/appkit-native-timeline-cue-body-proof.APac7n/cue-lyric-shared-en2-visible/)

署名済みarm64実行ファイルのSHA-256は `d49feb94fc9d19f5c16b0365540719ea17603303a1b43eb15cd64c5bc07c6076`、ZIPは `31a17120c08cda65113ac5cb7ae61b7eaa885d44e11c82dad70b4b548a829bf7`。標準160件と比較159件のCTest、展開後の署名、再リンクした実行コードとの一致を確認した。描画143単位のJUCEヘッダー参照と、アプリ側74単位のJUCE描画・文字・画像への直接参照は各0件だった。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-cue-body-fixed-signed.zYWhqX/)

歌詞を移動して保存したProjectを別プロセスで開いた。Core Audio 48 kHzで「歌詞 A」を4,608 tick、「Lyric B」を3,841 tickで受信し、非ゼロ427,387フレームを生成して自然終了した。外部callback欠落、ルーティング欠落、レンダー期限超過は各0件だった。0〜7,680 tickの範囲WAVは240,000フレームで、先行と全バイト一致した。[別起動・通知・範囲WAV](../../local/juce-retirement-dec01/appkit-native-timeline-cue-body-proof.APac7n/replay/report.json)

`Vertical Integration.pro` の横縦4試行では、各24回のスクロールと14回のズームがすべて反映した。画面反映p95は先行から候補へ、横スクロール50.514→42.564 ms、横ズーム59.964→57.602 ms、縦スクロール45.310→40.142 ms、縦ズーム43.777→38.880 msだった。48 kHzの音声は4試行とも自然終了し、外部callback欠落、ルーティング欠落、レンダー期限超過は各0件だった。[横縦4試行の計時](../../local/juce-retirement-dec01/appkit-native-timeline-cue-body-proof.APac7n/timing/comparison.json)

候補273ファイルと検証資料1,145ファイルをCT2000X8に保管した。ハッシュ、モード、リンク先と展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-timeline-cue-body-2026-12-06.tsv)

## 残る時刻トラックのスコア入力

独立方式の横Timelineで、Tempo、TimeSig、Band、Chordmap、Signposts、Chords、Groove、Style、Segment Trigger、Scriptのスコア入力をMarkerとLyricと同じAppKitビューへ接続した。トラックの配置表から、その座標を受け持つ行を選ぶ。[トラック本体](../../apps/desktop/src/editors/Timeline.cpp)

英語2×で `Event Track Study.pro`、`S4 Integration.pro`、`Vertical References.pro` を開き、選択位置、右クリック、メニュー項目と有効状態、Properties、無変更保存を照合した。11箇所の各4,704画素が先行 `d49feb94…` と一致した。Triggerでは `Segment/Motif Trigger Properties` のSegmentが `Vertical References: 01 Child` と表示された。共有方式と日本語1×でも `Event Track Study.pro` の時刻・参照トラックを試験した。[画素と位置](../../local/juce-retirement-dec01/appkit-native-timeline-timed-bodies-proof.dchx0y/timed-bodies-comparison.log) · [TriggerのProperties](../../local/juce-retirement-dec01/appkit-native-timeline-timed-bodies-proof.dchx0y/timed-refs-candidate-en2-visible/segmentref-properties.ax) · [共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-timed-bodies-proof.dchx0y/cues-candidate-en2-0-drag0/) · [日本語1×](../../local/juce-retirement-dec01/appkit-native-timeline-timed-bodies-proof.dchx0y/cues-candidate-ja1-1-drag0/)

横表示の `Vertical References.pro` で、Triggerの23→791 tickとScriptの0→768 tickを操作し、同拍のTrigger 55 tickとScript 96 tickを保持した。両イベントでプレビューをEscで取り消し、確定、Undo／Redo、保存を照合した。移動を保存したSGPは、Trigger・Scriptとも先行と全バイト一致した。[ドラッグと独立RIFF検査](../../local/juce-retirement-dec01/appkit-native-timeline-timed-bodies-proof.dchx0y/timed-refs-candidate-en2-1-drag1/timed-bodies.json)

署名済みarm64実行ファイルのSHA-256は `df209170fd57075a675aed9366b6a015168ef218dcd6427c50db61e8b3b1cdf6`、ZIPは `01c90e133ce637241e5d3910d56eb058dcbc2514af236a4457c745caf138ceb1`。標準160件と比較159件のCTest、展開後の署名、再リンクした実行コードとの一致を確認した。描画143単位のJUCEヘッダー参照と、アプリ側74単位のJUCE描画・文字・画像への直接参照は各0件だった。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-timed-bodies-signed.Wl38kO/)

候補273ファイル、検証資料676ファイルをCT2000X8に保管した。ハッシュ、モード、リンク先と展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-timeline-timed-bodies-2026-12-06.tsv)

## MuteとWaveのスコア入力

独立方式の横Timelineで、Muteの拍入力とWaveの選択・移動・リサイズをAppKitへ接続した。Waveの右端を判定する処理は、AppKitと既存の入力方式で共用する。[スコア入力](../../apps/desktop/src/editors/Timeline.cpp)

`Event Track Study.pro` でPChannel 1の1,536と3,072 tickの拍を消音し、既存の消音を保持した。`Layer Study.pro` のChimeでは別々の作業コピーで開始0→500 msと、長さ1,000→1,250 msを確認した。英語2×の3操作でプレビュー、Esc後、Redo後の各4,368画素が先行 `df209170…` と一致した。取消し・編集・Undo・Redoで保存したSGPも先行と全バイト一致した。共有方式と日本語1×でMuteとWave移動を再試験した。[画素、保存と独立RIFF検査](../../local/juce-retirement-dec01/appkit-native-timeline-mute-wave-body-proof.v1R7bD/comparison.log) · [共有方式のMute](../../local/juce-retirement-dec01/appkit-native-timeline-mute-wave-body-proof.v1R7bD/mute-candidate-en2-0/) · [共有方式のWave](../../local/juce-retirement-dec01/appkit-native-timeline-mute-wave-body-proof.v1R7bD/wave-move-candidate-en2-0/) · [日本語1×のMute](../../local/juce-retirement-dec01/appkit-native-timeline-mute-wave-body-proof.v1R7bD/mute-candidate-ja1-1/) · [日本語1×のWave](../../local/juce-retirement-dec01/appkit-native-timeline-mute-wave-body-proof.v1R7bD/wave-move-candidate-ja1-1/)

署名済みarm64実行ファイルのSHA-256は `7257fcda696d243ce14760bb36923a272473facf543d90ea505ddcdc72a5cab5`、ZIPは `82d3607e9f4b292e53a5a6d278d3c15241e8f28f98a23f851ea5a87d5ea0efb9`。標準160件と比較159件のCTestと、展開後の署名、再リンクした実行コードとの一致を確認した。描画143単位のJUCEヘッダー参照とアプリ側74単位のJUCE描画・文字・画像への直接参照は各0件だった。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-mute-wave-body-signed.yXEgpb/)

時刻トラック、MuteとWaveの入力を含む同候補を `d49feb94…` と比較した。横縦の各24回のスクロールと14回のズームは全試行で反映し、48 kHzの外部callback欠落、ルーティング欠落、レンダー期限超過は各0件だった。画面反映p95は先行から候補へ、横スクロール40.941→51.961 ms、横ズーム54.109→59.047 ms、縦スクロール44.234→44.182 ms、縦ズーム61.298→56.595 msだった。[横縦4試行の計時](../../local/juce-retirement-dec01/appkit-native-timeline-mute-wave-body-proof.v1R7bD/timing/comparison.json)

Mute、Wave移動、Waveリサイズを保存した各Projectを別プロセスで再生した。Core Audio 48 kHzではMuteで非ゼロ427,387フレーム、Waveの2ケースで各106,464フレームを生成し、自然終了した。外部callback欠落、ルーティング欠落、レンダー期限超過は各0件だった。範囲WAVはMuteの240,000フレーム、Wave移動とリサイズの各192,000フレームがそれぞれ先行と全バイト一致した。[別起動・範囲WAV・Core Audio](../../local/juce-retirement-dec01/appkit-native-timeline-mute-wave-body-proof.v1R7bD/replay-in-range/report.json)

候補273ファイル、検証資料910ファイルをCT2000X8に保管した。ハッシュ、モード、リンク先と展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-timeline-mute-wave-body-2026-12-06.tsv)

## Sequence音符のスコア入力

独立方式のSequenceで、音符の選択、移動、左右端のリサイズとベロシティをAppKit入力へ接続した。先行と同じカーソル素材とホットスポットを使う。ベロシティではAppKitの上下リサイズカーソルを使う。[入力とカーソル](../../apps/desktop/src/editors/Timeline.cpp)

`Controller Proof.pro` の `Curve Proof.sgp` でMIDI音程74の音符を比較した。移動では1,152→1,920 tickとMIDI音程74→75、左端では開始1,344 tick・長さ1,344 tick、右端では長さ1,728 tick、ベロシティでは85→118を確認した。各操作でEsc、確定、Undo／Redoと保存を比較し、編集したSGPは各ケースで先行 `7257fcda…` と全バイト一致した。英語2×のカーソル4枚の各14,400画素と、ドラッグ中の4領域の各10,752画素が先行と一致した。日本語1×と共有方式でも4操作を照合した。[保存・独立RIFF検査・カーソルとプレビュー](../../local/juce-retirement-dec01/appkit-native-timeline-sequence-score-proof.RJuUWO/comparison.log) · [日本語1×](../../local/juce-retirement-dec01/appkit-native-timeline-sequence-score-proof.RJuUWO/sequence-candidate-ja1-1/) · [共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-sequence-score-proof.RJuUWO/sequence-candidate-en2-0/)

署名済みarm64実行ファイルのSHA-256は `6da15caf893e561915a2ca020fdf7110372c42b8d56769fdba7ada6f65bb3c48`、ZIPは `e3a8a48db6c5c5df6527c7ee6cf11d1193b816e8c80fea901d723bd69d9c0a43`。標準160件と比較159件のCTestと、展開後の署名、再リンクした実行コードとの一致を確認した。描画143単位のJUCEヘッダー参照とアプリ側74単位のJUCE描画・文字・画像への直接参照は各0件だった。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-sequence-score-signed.HS2NXK/)

移動した音符を保存したProjectを先行と候補で別起動して再生した。61,440 tickで自然終了し、Core Audio 48 kHzの非ゼロ236,271フレームと無音への復帰が一致した。外部callback欠落、ルーティング欠落、レンダー期限超過は各0件だった。0〜7,680 tickの範囲WAVは240,000フレームで全バイト一致した。[別起動・Core Audio・範囲WAV](../../local/juce-retirement-dec01/appkit-native-timeline-sequence-score-proof.RJuUWO/replay-natural/report.json)

候補273ファイルと検証資料256ファイルをCT2000X8に保管した。ハッシュ、モード、リンク先と展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-timeline-sequence-score-2026-12-06.tsv)

## Sequence CCとParameter曲線のスコア入力

独立方式の横Timelineで、Sequence CCとParameter Controlのスコア入力をAppKitへ接続した。曲線のヒット判定とカーソルの選択は既存の方式と共用し、AppKitでクロスヘア、移動、斜めリサイズを提示する。[曲線入力](../../apps/desktop/src/editors/Timeline.cpp) · [カーソルの提示](../../apps/desktop/src/appearance/AppKitEditorPointer_mac.mm)

`Curve Proof.sgp` のPBendでは頂点をドラッグし、開始1,152 tickを保持して長さ2,076→2,640 tick、RIFFの終点値11,180→14,661を確認した。`SfxAlarm.sgp` のEcho1:WetDryMixでは選択枠から値方向へ移動し、開始・終了値25／55→43.75／73.75を確認した。英語2×の両ケースでプレビュー・確定後の各17,112画素、Esc・確定・Undo／Redoの保存SGPが先行 `6da15caf…` と一致した。Sequence CCは日本語1×と共有方式でも照合した。[画素・保存・独立RIFF検査](../../local/juce-retirement-dec01/appkit-native-timeline-curve-bodies-proof.NYxdt3/comparison.log) · [日本語1×](../../local/juce-retirement-dec01/appkit-native-timeline-curve-bodies-proof.NYxdt3/cc-candidate-ja1-1-endpoint/) · [共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-curve-bodies-proof.NYxdt3/cc-candidate-en2-0-endpoint/)

署名済みarm64実行ファイルのSHA-256は `a66c8be5a3980079fbdff8ab61b0458076e0924e325af7cc6a5a2408c5cbea61`、ZIPは `8fc189fa6e28ca7b60233cee67e57b558062b3aacb2c51f856718f9da0ced46a`。標準160件と比較159件のCTest、展開後の署名、再リンクした実行コードとの一致を確認した。描画143単位のJUCEヘッダー参照とアプリ側74単位のJUCE描画・文字・画像への直接参照は各0件だった。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-curve-bodies-signed.IvXaUm/)

候補273ファイルと検証資料271ファイルをCT2000X8に保管した。ハッシュ、モード、リンク先と展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-timeline-curve-bodies-2026-12-06.tsv)

## 内蔵Patternロールのスコア入力

独立方式の内蔵PatternロールにAppKitの入力面を配置した。既存のロールと同じ音符ヒット判定を使い、左右端で横リサイズカーソルに切り替える。端点の診断も、既存のJUCEカーソル状態から同じ座標判定へ切り替えた。[入力面](../../apps/desktop/src/editors/PatternRoll.cpp) · [配置と端点診断](../../apps/desktop/src/editors/Timeline.cpp) · [修正前候補の保管台帳](../../local/external-storage/juce-retirement-native-timeline-pattern-roll-before-pointer-monitor-2026-12-06.tsv)

`CC Study.pro` の `Single.sgp` を英語2×と日本語1×で操作した。MIDI音程60→61、左端のGrid 2→3・長さ6,912→6,720 tick、右端の長さ6,912→6,528 tickを確認した。Esc、確定、Undo／Redoと保存、右クリックからの復帰とF11を照合した。英語2×で3種のプレビューの各15,360画素と保存したSGPは、先行 `a66c8be5…` と一致した。共有方式でも同じ操作を再試験した。[画素・保存・独立RIFF検査](../../local/juce-retirement-dec01/appkit-native-timeline-pattern-roll-proof.Z1oFAf/comparison.log) · [日本語1×](../../local/juce-retirement-dec01/appkit-native-timeline-pattern-roll-proof.Z1oFAf/pattern-candidate-ja1-focused/) · [共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-pattern-roll-proof.Z1oFAf/pattern-candidate-en2-shared/)

署名済みarm64実行ファイルのSHA-256は `4b9d8b37f67402b2b2dd7d9ae65ba3053ab422711f54e48cdad13b4ba96633dd`、ZIPは `5259daa37c796ea7b5c1e58c5af3f677116e271db60efb26e29c08b7e929b247`。標準160件と比較159件のCTest、展開後の署名、再リンクした実行コードとの一致を確認した。描画143単位のJUCEヘッダー参照とアプリ側74単位のJUCE描画・文字・画像への直接参照は各0件だった。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-pattern-roll-focused-signed.57p59x/)

候補273ファイルと検証資料239ファイルをCT2000X8に保管した。ハッシュ、モード、リンク先と展開候補の署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-native-timeline-pattern-roll-2026-12-06.tsv)

## 内蔵PatternのCCとSwitch Point

独立方式の横Timelineで、内蔵PatternのCCとSwitchのスコア入力を共用AppKit面へ接続した。`CC Study.pro` の `Single.sgp` でPBendの「Draw Curve」を選び、プレビュー、Esc、確定、Undo／Redoと保存を照合した。「Insert Switch Point」からGrid 17に「Enter and Exit」を挿入し、同じ履歴を確認した。[スコア入力](../../apps/desktop/src/editors/Timeline.cpp)

英語2×の曲線プレビューとSwitch確定の各11,484画素、両ケースの保存SGPが先行 `4b9d8b37…` と一致した。RIFFではCCが `crve` に曲線を1件追加し、Switchは `mrkr` と `prth` の点数を更新した。日本語1×と共有方式でも同じ操作を照合した。[画素・保存・独立RIFF検査](../../local/juce-retirement-dec01/appkit-native-timeline-pattern-cc-switch-proof.dWIQCr/comparison.log) · [日本語1×](../../local/juce-retirement-dec01/appkit-native-timeline-pattern-cc-switch-proof.dWIQCr/pattern-tracks-candidate-ja1/) · [共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-pattern-cc-switch-proof.dWIQCr/pattern-tracks-candidate-en2-shared/)

署名済みarm64実行ファイルのSHA-256は `cb6d96081df954de97f3a5fbac025b0a8d79d60ae0628119cc7a111543228f65`、ZIPは `40d08662b91b098a11c62d9d2c6df2a1dc697abd309e2da0b2d18d5edba22530`。標準160件と比較159件のCTest、展開後の署名、再リンクした実行コードとの一致を確認した。描画143単位のJUCEヘッダー参照とアプリ側74単位のJUCE描画・文字・画像への直接参照は各0件だった。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力がある。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-pattern-cc-switch-signed.yhhIMd/)

## Sequence鍵盤の押下と解放

独立方式の横Timelineで、Sequence鍵盤の押下と解放をスコアと同じAppKit入力面へ接続した。初回候補 `41ce2b08…` では押鍵中にEscを押すと、マウスを離しても押鍵色が残った。Escを受けたCanvasで押鍵状態を解除し、該当パートの鍵盤を再描画する。修正候補ではマウスを離す前に押鍵色が消え、解放後の2,024画素と一致した。[実装](../../apps/desktop/src/editors/Timeline.cpp) · [修正前](../../local/juce-retirement-dec01/appkit-native-timeline-keyboard-proof.hMDWVv/keyboard-cancel-before-fix-en2/key-cancel-pixels.json) · [修正後](../../local/juce-retirement-dec01/appkit-native-timeline-keyboard-proof.hMDWVv/keyboard-fixed-cancel-en2/key-cancel-pixels.json)

`Keyboard Project.pro` の作業コピーで横Timelineの空白をクリックし、編集カーソルを1,152 tickに置いてから両パートを試聴した。独立方式の英語2×・日本語1×と共有方式の英語2×の全試行で、編集カーソルと横位置を保持し、Primaryは停止したまま0 tickだった。48 kHzのCore Audio callbackでは、PChannel 1は非ゼロ出力45,228 frames・DLS 0 frames、PChannel 2はDLS 12,719 framesだった。callback欠落・処理期限超過・経路欠落は0件。Project・両Segment・DLSの4ファイルは操作前後で全バイト一致し、英語2×では両パートの押下前・押下中・解放後の各2,024画素が先行 `cb6d9608…` と一致した。[画素と入力の照合](../../local/juce-retirement-dec01/appkit-native-timeline-keyboard-proof.hMDWVv/keyboard-fixed-comparison.log) · [英語2×](../../local/juce-retirement-dec01/appkit-native-timeline-keyboard-proof.hMDWVv/keyboard-fixed-press-en2/keyboard.json) · [日本語1×](../../local/juce-retirement-dec01/appkit-native-timeline-keyboard-proof.hMDWVv/keyboard-fixed-press-ja1/keyboard.json) · [共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-keyboard-proof.hMDWVv/keyboard-fixed-shared-en2/keyboard.json)

署名済みarm64実行ファイルのSHA-256は `c1a16f4738aeed7b34dc2817b61fd6b12a32fb3fc3481f449df556b7d5ca2511`、ZIPは `54b526befec3f9f80aa6ed60e4814387b699c7bd092afb9778f1165dd923e133`。標準160件と比較159件のCTest、ZIP展開後の署名、arm64を確認した。署名済み実行ファイルの命令領域は再リンク結果と一致した。描画143単位のJUCEヘッダー参照と製品側74単位のJUCE描画・文字・画像への直接参照は各0件。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。修正前後の候補と検証資料はCT2000X8へ照合保管した。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-keyboard-cancel-signed.dn9QUA/) · [保管台帳](../../local/external-storage/juce-retirement-native-timeline-keyboard-2026-12-06.tsv)

## Tempo・TimeSig・Bandのトラック名欄

独立方式の横Timelineで、Tempo・TimeSig・Bandのトラック名欄を既存のスコアと同じAppKit入力面に載せた。行の種類を配置表から判定し、左端のトラック選択とヘッダー幅を変える境界には既存の専用入力を使う。[実装](../../apps/desktop/src/editors/Timeline.cpp)

`Event Track Study.pro` の作業コピーで3欄をクリックし、F11でそれぞれのTrack Propertiesを開いた。右クリックでTempoとTimeSigは各15項目、Bandは28項目を表示し、項目名・有効状態と編集カーソル保持が先行 `c1a16f47…` と一致した。英語2×の選択前後の各3,456画素、日本語1×と共有方式、無変更保存後の5ファイルのSHA-256を照合した。[英語2×の画素・メニュー・保存](../../local/juce-retirement-dec01/appkit-native-timeline-timing-headers-proof.gviZGu/timing-headers-comparison.log) · [日本語1×](../../local/juce-retirement-dec01/appkit-native-timeline-timing-headers-proof.gviZGu/timing-headers-candidate-ja1/timing-headers.json) · [共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-timing-headers-proof.gviZGu/timing-headers-candidate-shared-en2/timing-headers.json)

署名済みarm64実行ファイルのSHA-256は `275f3430d7fc18232c7dde9d70c9cfd68dc8c1bcb6596952efbe1693f6ba4e06`、ZIPは `52ef5f183c78905ac985e0baa01742dea620d3e138a68486c82cf4e41a6eebbc`。標準160件と比較159件のCTest、ZIP展開後の署名、再リンクした命令領域との一致を確認した。描画143単位のJUCEヘッダー参照と製品側74単位の描画・文字・画像への直接参照は各0件。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-timing-headers-signed.Drejse/)

`Vertical Integration.pro` の同一入力で比較候補と新候補の横・縦を計4試行した。全試行でスクロール24回とズーム14回が画面に反映し、48 kHz再生は1回周回して自然終了した。外部callback欠落、経路欠落、処理期限超過は各0件だった。画面反映p95は先行から候補へ、横スクロール48.131→43.139 ms、横ズーム64.601→53.866 ms、縦スクロール47.012→39.501 ms、縦ズーム46.679→43.130 msだった。候補275ファイルと検証資料709ファイルはCT2000X8に照合保管した。[可視更新と48 kHz再生](../../local/juce-retirement-dec01/appkit-native-timeline-timing-headers-proof.gviZGu/timing/comparison.json) · [保管台帳](../../local/external-storage/juce-retirement-native-timeline-timing-headers-2026-12-06.tsv)

## 時刻トラック9種のトラック名欄

独立方式の横Timelineで、Style、Groove、Lyric、Marker、ChordMap、SignPost、Chord、SegmentRef、Scriptのトラック名欄を、Tempo・TimeSig・Bandと同じAppKit入力面に載せた。スコアとトラック名欄は既存の選択・コンテキスト処理を使う。左端のトラック選択とヘッダー幅の境界には専用の入力面を使う。[実装](../../apps/desktop/src/editors/Timeline.cpp)

`Event Track Study.pro`、`S4 Integration.pro`、`Vertical References.pro` の作業コピーで、選択とF11のTrack Properties、右クリック、編集カーソルと横位置の保持を照合した。ChordMapでは右クリックでTrack Propertiesを直接開き、ほかの8欄はメニューを表示した。独立方式の英語2×と日本語1×、共有方式の英語2×で9欄すべてを試験した。英語2×の選択前後の各3,456画素、メニューの項目名と有効状態、保存後の3 Projectの13ファイルが先行 `275f3430…` と一致した。[画素・メニュー・保存](../../local/juce-retirement-dec01/appkit-native-timeline-event-headers-proof.bFzwyY/event-headers-comparison.log) · [日英と共有方式](../../local/juce-retirement-dec01/appkit-native-timeline-event-headers-proof.bFzwyY/)

署名済みarm64実行ファイルのSHA-256は `e7fe465357ce9bd1ab8da357fb3312226e2c144cccb965421f4dc8b001709879`、ZIPは `876ac5f9fbef612f9c0a59a0e79fdd8562f2656cf2c0c15507ced9bdfccc76eb`。標準160件と比較159件のCTest、ZIP展開後の署名、再リンクした命令領域との一致を確認した。描画143単位のJUCEヘッダー参照と製品側74単位の描画・文字・画像への直接参照は各0件。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-event-headers-signed.TA2F4p/) · [保管台帳](../../local/external-storage/juce-retirement-native-timeline-event-headers-2026-12-06.tsv)

## Mute・Wave・Parameter・内蔵PatternとSequence CCの見出し

独立方式の横Timelineで、Mute、Wave、Parameter、内蔵Pattern、SequenceのCC欄をAppKitの入力面に載せた。操作対象は実際に描画する行から判定し、左端のトラック選択、ヘッダー幅の境界、開閉ボタンとバーはそれぞれの専用入力で扱う。[実装](../../apps/desktop/src/editors/Timeline.cpp)

5つのProjectの作業コピーで、名欄とCC欄の選択、F11、右クリックのメニュー、編集カーソルと横位置の保持を確認した。独立方式の英語2×・日本語1×と共有方式の英語2×で計15試行。英語2×で選択前後の各3,456画素、Propertiesのタイトル、各メニューの項目名と有効状態、無変更保存後の20ファイルが先行 `e7fe4653…` と一致した。内蔵Pattern名欄のダブルクリックは、どちらの候補でも `Pattern Track: Single - Pattern` を開いた。[先行と一致した画素・メニュー・保存](../../local/juce-retirement-dec01/appkit-native-timeline-lane-headers-proof.Jvknp0/lane-headers-comparison.log) · [子文書の起動](../../local/juce-retirement-dec01/appkit-native-timeline-lane-headers-proof.Jvknp0/pattern-header-open-candidate-en2/lane-headers.json) · [日英と共有方式の記録](../../local/juce-retirement-dec01/appkit-native-timeline-lane-headers-proof.Jvknp0/)

署名済みarm64実行ファイルのSHA-256は `211254c07cd36a1ceec5e77d3c4c02aa3b3d71c2f3358983176abebc0ab09837`、ZIPは `5023cd58b3579950e54d17466d20f4e67726c3fc6ececb47e145b151b663a538`。標準160件と比較159件のCTest、ZIP展開後の署名、再リンクした命令領域との一致を確認した。描画143単位のJUCEヘッダー参照と、製品側74単位の描画・文字・画像への直接参照は各0件。静的リンクには `juce_graphics` 18入力と `juce_gui_basics` 5入力が残る。[候補と監査](../../local/juce-retirement-dec01/appkit-native-timeline-lane-headers-signed.MCvEuQ/)

`Vertical Integration.pro` の同一入力で先行と候補の横・縦を計4試行した。全試行でスクロール24回とズーム14回が画面に反映し、48 kHz再生は1回周回して自然終了した。外部callback欠落、経路欠落、処理期限超過は各0件だった。画面反映p95は、横スクロール50.556→43.347 ms、横ズーム55.585→64.327 ms、縦スクロール38.817→43.510 ms、縦ズーム40.508→41.836 msだった。[可視更新・描画領域・48 kHz再生の比較](../../local/juce-retirement-dec01/appkit-native-timeline-lane-headers-proof.Jvknp0/timing/comparison.json) · [保管台帳](../../local/external-storage/juce-retirement-native-timeline-lane-headers-2026-12-06.tsv)

## 作業の再開地点

2026-12-06に後継計画へ移管した。移管時のAppKitキーボード差分はコード調査に記録し、その後の検証結果を完了計画に反映した。[完了判定](../plans/macos-juce-rendering-retirement-completion-plan.md#2026-12-06の完了判定) · [コード調査](macos-juce-retirement-source-survey-2026-12-06.md)

候補 `211254c0…` で、独立方式の横Timelineの残るトラック名欄とSequence CCの入力を照合した。編集本体の埋め込みpeerを外すため、次はCanvasのキーボード入力とフォーカスをAppKitの入力面から受ける。横Timelineのバーは現在 `Canvas::syncNativeDocumentScrollbars` がJUCE peerから親ビューを取得し、TreeからのWaveのドロップ先には `Workspace::editorInputAtScreen` が返す編集コンポーネントを使う。入力面の移行と併せてこの2経路を直接ホストに接続し、共有方式と縦Timelineを続ける。[計画の現在の残件](../plans/macos-juce-rendering-retirement-plan.md#現在の残件)
