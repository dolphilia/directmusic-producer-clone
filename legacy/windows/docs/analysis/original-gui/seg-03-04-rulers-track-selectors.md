# SEG-03・04 時計と音符のルーラー、トラック選択ボタン

2026-11-16（日本時間）。DirectMusic Producer 5.3.0.900 の調査用コピー、PID 8000。撮影時は1280×800 px、96 DPI、親子ウィンドウ最大化、画像1280×752 px。座標は親ウィンドウ画像の原点から。青い光と大きな黒い矢印は操作ツールの表示。小節・時刻にはテンポと拍子が途中で変わる `Segment1.sgp`、トラック選択には10トラックを含む `DenseStrips.sgp` を複製して使った。 [重点調査計画](focused-investigation-plan.md#3-timeline-上端のボタンと各トラック左端のボタン) · [実行記録](../../../work/original-gui/SEG-03-04-rulers-track-selectors/20261116T0722548511942Z/run.json) · [入力素材](../../../work/original-gui/SEG-03-04-rulers-track-selectors/20261116T0722548511942Z/fixture.json) · [掲載画像との対応](../../../work/original-gui/SEG-03-04-rulers-track-selectors/20261116T0722548511942Z/published-figures.json)

## 時計と音符

左上に幅約16 pxの時計（x263、y115、UIA `R`・ID 109）と音符（x263、y130、UIA `M`・ID 110）が縦に並ぶ。時計は上段の実時間、音符は下段の小節番号を切り替えた。初回は小節だけ。時刻と小節の描画領域は各約16 px、Tempo の上端は y138。表示を一段にしても、使われていない側の高さは残った。両方ともマウスが上に来た時点から Windows の標準 `Arrow`。時計上に待機した試行で説明のポップアップは出ず、ステータスの先頭欄は `For Help, press F1` を表示した。 [カーソルと捕捉サンプル](../../../work/original-gui/SEG-03-04-rulers-track-selectors/20261116T0722548511942Z/audit.json) · [時計上で待機した画面](../../../work/original-gui/SEG-03-04-rulers-track-selectors/20261116T0722548511942Z/captures/07-clock-hover-after-dwell.jpg)

| 直前 → 入力 | 直後 |
| --- | --- |
| 初期の小節のみ → 音符 | 小節のみ。最後に残った段を保つ |
| 小節のみ → 時計 | 上に時刻、下に小節。基準倍率では時刻が `00, 01, 02, 03 …` |
| 両段 → 音符 | 時計の上段だけ。先頭付近の表示が `00, 02, 04, 06 …` に間引かれる |
| 時計のみ → 時計 | 時計のみ。最後に残った段を保つ |
| 時計のみ → 音符 | 下段の小節が復帰。この時点は上段が間引かれたまま |
| 両段のまま横ズーム・横スクロール → 時計 | 小節だけが残り、上段は空白 |

切替前に Sequence で x702 を指定。最初の数回の同倍率での切替で Offset 5.753秒、位置線 x702、4/4 側150 px/小節、6/8 側約112.5 px/小節、6/8 の始点 x724、ピアノロール上端 y182 を保った。両段に戻した後に横ズームを一段上げると、上段が再び1秒ごとの表示になった。位置線 x702 と Offset は保たれ、6/8 の始点は x730。横スクロールで両方の変更点を左の画面外へ送ると、最初に全体が見える小節は第9小節。時刻段には `13` 秒台以降を表示し、Tempo と TimeSig の行には薄い `120.00` と `6/8` が出た。

![小節のみ。時計は小節の上の空き段の左にある](figures/seg-ruler-track-button-01-music-only.jpg)
![時計を押すと時刻と小節が二段になる](figures/seg-ruler-track-button-02-both.jpg)
![音符を押すと上段の時刻だけになる](figures/seg-ruler-track-button-03-clock-only.jpg)
![残った時計を押しても時刻段が保たれる](figures/seg-ruler-track-button-04-clock-kept.jpg)
![音符で両段へ戻した直後。先頭付近の時刻ラベルは引き続き間引かれている](figures/seg-ruler-track-button-05-both-restored.jpg)
![横ズーム後。1秒ごとの上段目盛りと 6/8 の境界が見える](figures/seg-ruler-track-button-06-ruler-zoom.jpg)
![変更点を越えて横スクロール。左側に薄いテンポと拍子](figures/seg-ruler-track-button-07-ruler-scroll.jpg)
![時計を押して小節だけにした状態](figures/seg-ruler-track-button-08-clock-off.jpg)

基準倍率に戻してもう一度両段を表示し、Ctrl+S。Ctrl+F4 で子ウィンドウを閉じ、同じ `Segment1` 行をダブルクリックすると、時刻段は空白で小節のみ、Offset は先頭の0秒になった。固定入力と保存した SGP の RIFF 末端チャンクを比較すると、差分はルートの `guid` 16バイト。拍子、テンポ、ノートを含むトラックと設計情報の各チャンクの内容は一致した。 [保存前後の比較](../../../work/original-gui/SEG-03-04-rulers-track-selectors/20261116T0722548511942Z/audit.json) · [両段を表示した状態で保存した SGP](../../../work/original-gui/SEG-03-04-rulers-track-selectors/20261116T0722548511942Z/saved/18-rulers-both.sgp)

![同じ Segment を開き直した後。小節のみで Offset 0秒](figures/seg-ruler-track-button-09-reopen.jpg)

### 押下中の描画

同じ調査用 Producer で `DenseStrips.sgp` を開き、時計 (263, 115) と音符 (263, 130) の各ボタンで始点から右に2 pxだけ引き、ボタン内で放した。時計 ID 109 の実画面範囲は x256–270、y108–122、音符 ID 110 は x256–270、y123–137。マウス捕捉と同期して各ネイティブ `Button` の描画面（15×15 px）を取得した。

両方とも押下中は左上の白い縁が灰色になり、アイコンが右下へ各1 px移動した。解放後は枠・アイコンとも押下前の画素と一致した。ルーラー段の表示状態は、解放後の全景で切替を確認した。表示する方向と隠す方向で、押下前・中・後の各画像は同じ SHA-256 だった。音符を表示し直してから時計を隠し、開始時の小節だけの表示へ戻した。 [採取条件と時刻](../../../work/original-gui/SEG-03-04-rulers-track-selectors/20261116T0836315420000Z/run.json) · [原本の対応と画素比較](../../../work/original-gui/SEG-03-04-rulers-track-selectors/20261116T0836315420000Z/published-figures.json)

時計ボタン。左から押下前、押下中、解放後。ネイティブ描画面をそれぞれ6倍に拡大した。

![時計ボタンは押下中に縁が沈み、アイコンが右下へ移動する](figures/seg-ruler-track-button-26-clock-press.png)

音符ボタン。同じ順序と倍率。

![音符ボタンも同じ押下表示になり、解放後に元へ戻る](figures/seg-ruler-track-button-27-music-press.png)

## 左端のトラック選択ボタン

細長いボタンはトラック名・鍵盤の列の左側にある。未選択は灰色、選択時に赤い帯が出た。展開した Guide の行が始まる y204 付近から CC 行の下 y427 付近まで続き、折りたたむと Guide の一行分（赤の測定は y204〜224）。画面中央では赤い塗りを x184〜189 で測れた。折りたたんだ Guide で x184、187、190 に同じ右向きの独自カーソルが出て選択を切り替えられた。x192 の名前側では標準 `Arrow` に変わり、Guide がアクティブになった。TimeSig、Marker、Bands の左端も同じ独自カーソル。TimeSig の名前と Sequence 右端の開閉ボタンは標準 `Arrow`、Guide のノート上の今回の (572, 255) は `SizeNS`。 [画素測定](../../../work/original-gui/SEG-03-04-rulers-track-selectors/20261116T0722548511942Z/selector-pixels.json) · [カーソルの採取値](../../../work/original-gui/SEG-03-04-rulers-track-selectors/20261116T0722548511942Z/audit.json)

![Guide の左端で採取した右向きカーソル](figures/seg-ruler-track-button-25-selector-cursor.png)
![DenseStrips を開いた直後。Guide は展開され、Marker は一行](figures/seg-ruler-track-button-10-selector-baseline.jpg)
![Guide の左端をクリックすると赤い帯。下の CC 欄まで続く](figures/seg-ruler-track-button-11-guide-on.jpg)
![同じ場所を再クリックして Guide を解除](figures/seg-ruler-track-button-12-guide-off.jpg)

1. TimeSig (187, 169)、Marker (187, 439) の順にクリックすると、修飾キーなしで両方の左端が赤になった。位置線と Offset は0秒に留まり、F11 はアクティブだった **Pattern Track Properties** を開いた。TimeSig の名前 (226, 169) をクリックすると時間領域が淡黄色になって **TimeSig Track Properties** に切り替わり、両方の赤い左端は維持された。
2. ルーラーの (392, 130) → (567, 130) で第2〜4小節を反転。時刻は0.600秒、反転した時間領域は選択済みの TimeSig と Marker に現れた。Guide の左端 (187, 224) を加えると Guide の同じ時間範囲も黒、範囲内のノートは赤になった。Edit では Cut、Copy、Delete が表示された。 [左端の複数選択と貼付先を以前に保存で照合した調査](seg-15-multi-track-paste.md#1-トラック左端とルーラーの同時選択)
3. Guide の右端 (733, 213) をクリックして折りたたむと、左端の赤と小節の黒い範囲を維持。縮んだ左端の中央 (187, 214) をクリックすると Guide の赤と黒の範囲だけが解除された。TimeSig と Marker の範囲を保ったまま Guide の左端を再選択できた。ボタンのすぐ右 x192 をクリックした回では、ルーラーの反転範囲が消え、TimeSig と Marker の赤い帯は残った。
4. 再び展開し Guide のノート (572, 255) を選ぶと、ノートが赤、`Note 2.400` 秒、Offset 2.447秒。別の Marker 左端を押して解除しても、Guide の選択と Offset は維持された。右の縦スクロール後に現れた Bands の左端 (187, 575) では Bands が赤になり、線と Offset は同じだった。

![TimeSig と Marker の左端が同時に赤い](figures/seg-ruler-track-button-13-two-selected.jpg)
![2トラックを選んでも F11 の対象はアクティブだった Pattern](figures/seg-ruler-track-button-14-pattern-properties.jpg)
![TimeSig の名前をクリックすると Properties の対象が切り替わる](figures/seg-ruler-track-button-15-timesig-properties.jpg)
![ルーラー範囲が選択済みの2トラックに反映](figures/seg-ruler-track-button-16-range-two.jpg)
![Guide 左端を追加。黒い範囲と赤いノートが加わる](figures/seg-ruler-track-button-17-range-three.jpg)
![複数トラックと小節を選んだ状態の Edit メニュー](figures/seg-ruler-track-button-18-edit-menu.jpg)
![Guide を折りたたんでも左端と時間範囲が選択されたまま](figures/seg-ruler-track-button-19-collapsed.jpg)
![折りたたんだ Guide の左端を再クリック。Guide の黒い範囲だけが消える](figures/seg-ruler-track-button-20-collapsed-off.jpg)
![左端のすぐ右をクリック。Guide が淡黄色になり小節範囲は解除](figures/seg-ruler-track-button-21-label-outside.jpg)
![Guide のノート選択と TimeSig・Marker の左端選択が共存](figures/seg-ruler-track-button-22-note-selected.jpg)
![Marker の左端を解除しても Guide の Note と Offset は同じ](figures/seg-ruler-track-button-23-marker-off.jpg)
![縦スクロール後に Bands を選択。左端が赤くなった](figures/seg-ruler-track-button-24-bands-scroll.jpg)

初回試行での Ctrl・Shift 入力は後段の診断で追試した。今回の自動入力からスクリーンキーボードの Ctrl を押したところ、ホールド状態を確認できなかった。起動したスクリーンキーボードは Windows のキーボード設定からオフに戻し、ウィンドウ一覧で終了を確認した。[操作座標](../../../work/original-gui/SEG-03-04-rulers-track-selectors/20261116T0722548511942Z/input-details.jsonl) · [終了時の Producer](../../../work/original-gui/SEG-03-04-rulers-track-selectors/20261116T0722548511942Z/captures/50-producer-after-osk.jpg)

## 修飾キー付きクリック

`DenseStrips.sgp` を専用コピーで開き、1280×752 px で測った。操作ツールから実際に左端ボタンをクリックし、Producer のキューで対象の押下・解放に Ctrl の `MK_CONTROL`（8）または Shift の `MK_SHIFT`（4）を渡した。無修飾、Ctrl、Shift の押下・解放の値は順に 1/0、9/8、5/4。実キーは非押下のまま。元と同じハッシュの Timeline と Sequence をロードし、Timeline・Producer・Sequence のキー状態 API を観測したが、対象クリックの処理内で Ctrl・Shift の追加照会は記録されなかった。 [実行条件](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/run.json) · [入力、選択色、座標](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/selector-trials.json) · [API の照合](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/selector-summary.json) · [診断コード](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/selector-tools/sequence_preview.cpp)

Tempo (186, 148) を先に選び、TimeSig (186, 170) を挟んだ Chords (186, 192) をクリックした。左端の中心画素の赤色を採取し、毎回同じ開始状態へ戻して比較した。

| Chords のクリック | 1回目 | 2回目 |
| --- | --- | --- |
| 無修飾 | Tempo、Chords | Tempo |
| Ctrl | Tempo、Chords | Tempo |
| Shift | Tempo、Chords | Tempo |

3条件とも間の TimeSig は灰色のまま。選択済みの Tempo を残しながら Chords だけを切り替えた。

![無修飾で Tempo と Chords が赤になる](figures/seg-ruler-track-button-28-plain-pair.jpg)

![Ctrl を指定した Chords のクリック。2行だけが赤](figures/seg-ruler-track-button-29-ctrl-pair.jpg)

![Shift を指定した Chords のクリック。間の TimeSig は灰色](figures/seg-ruler-track-button-30-shift-pair.jpg)

![Shift を指定して Chords を再クリック。Tempo が残る](figures/seg-ruler-track-button-31-shift-toggle.jpg)

E5（Velocity 100）を選んだ状態で Ctrl 付きの TimeSig、続けて Shift 付きの Marker をクリックすると、両方の左端が赤くなった。E5 の赤い矩形、Sequence Properties、編集位置線 x366、Offset 0.338秒は保たれた。ルーラー (392, 127) → (567, 127) で範囲を指定した後も、Ctrl 付き Sequence、Shift 付き Chords を加えられた。この回の範囲は x392–566、Offset 0.600秒。Segment Properties と範囲の暗色表示を保持し、Edit の Cut・Copy・Delete は利用できた。 [ノート選択時の最初の図](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/selector-captures/14-note-selected-before-modifiers.jpg) · [時間範囲の最初の図](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/selector-captures/17-ruler-range-before-modifier.jpg)

![Shift 付きで Marker を加えた後も E5 と Properties を表示](figures/seg-ruler-track-button-32-shift-with-note.jpg)

![Ctrl で Sequence、Shift で Chords を加えた後もルーラー範囲を保持](figures/seg-ruler-track-button-33-shift-with-range.jpg)

![時間範囲とトラックを選択した状態の Edit メニュー](figures/seg-ruler-track-button-34-modifier-edit-menu.jpg)

終了時の保存確認では作業コピーへ保存し、Sequence イベントの順序に差が出た。音高・開始・オフセット・長さ・Velocity を含む60件のイベントの多重集合は一致した。終了後に素材と INI を初期ハッシュへ復元した。 [保存値の照合](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/selector-saved-audit.json) · [復元後のハッシュ](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/restored.json) · [原本と掲載画像の対応](../../../work/original-gui/SEG-sequence-selector-input-followup/20261116T093001812Z/published-figures.json)

## スクリーンキーボードと固定キーによる追試

2026-11-16。原版の EXE と同じ SHA-256 の独立したコピーで `DenseStrips.sgp` を開いた。Windows 標準のスクリーンキーボードを起動し、Ctrl (75, 261) と Shift (66, 218) を順にクリックした。両キーの保持表示は変わらず、操作ツールは Windows の権限差によるアクセシビリティの制限を報告した。 [起動直後の画像](../../../work/original-gui/SEG-03-04-screen-keyboard-modifiers/20261116T115722835Z/captures/02-osk-before.jpg) · [Shift を押した直後](../../../work/original-gui/SEG-03-04-screen-keyboard-modifiers/20261116T115722835Z/captures/04-osk-after-shift.jpg) · [画素の照合](../../../work/original-gui/SEG-03-04-screen-keyboard-modifiers/20261116T115722835Z/screen-pixels.json)

![Ctrl をクリックした直後のスクリーンキーボード](figures/seg-ruler-track-button-35-osk-ctrl.jpg)

固定キー機能をオンにした状態で Ctrl と O を別々に送ると、Open Project は開かなかった。同じ画面で Ctrl+O をまとめて送ると開いた。そのファイル名欄では Shift と A を別々に送ると小文字 `a` が入り、Shift+A をまとめて送ると大文字 `A` が続いた。この自動操作経路では次の入力に修飾キーを保持できなかったため、Windows 側での Ctrl・Shift 付きクリックは追試に回した。スクリーンキーボードを終了し、固定キー機能を開始時のオフに戻した。 [Ctrl の対照試験](../../../work/original-gui/SEG-03-04-screen-keyboard-modifiers/20261116T115722835Z/captures/08-direct-ctrl-o-positive.jpg) · [操作ログ](../../../work/original-gui/SEG-03-04-screen-keyboard-modifiers/20261116T115722835Z/operations.jsonl) · [復元記録](../../../work/original-gui/SEG-03-04-screen-keyboard-modifiers/20261116T115722835Z/restored.json)

![固定キーをオンにし、Shift と A を別々に送ったファイル名欄は小文字 a](figures/seg-ruler-track-button-36-sticky-shift-a.jpg)

![同じ欄に Shift+A をまとめて送ると大文字 A が続いた](figures/seg-ruler-track-button-37-direct-shift-a.jpg)

同じ原版コピーの 946×536 px のウィンドウで、Tempo (186, 155) → Chords (186, 198) → Chords → Tempo を通常クリックした。左端が赤くなったトラックは、Tempo のみ → Tempo と Chords → Tempo のみ → なし。間の TimeSig は灰色を保った。 [Chords の解除後](../../../work/original-gui/SEG-03-04-screen-keyboard-modifiers/20261116T115722835Z/captures/17-plain-chords-toggle.jpg) · [両方の解除後](../../../work/original-gui/SEG-03-04-screen-keyboard-modifiers/20261116T115722835Z/captures/18-plain-tempo-toggle.jpg) · [実行条件](../../../work/original-gui/SEG-03-04-screen-keyboard-modifiers/20261116T115722835Z/run.json) · [原本と掲載画像の対応](../../../work/original-gui/SEG-03-04-screen-keyboard-modifiers/20261116T115722835Z/published-figures.json)

![通常クリックで Tempo と Chords が赤になり、間の TimeSig は灰色](figures/seg-ruler-track-button-38-native-plain-pair.jpg)
