# Segmentの横スクロール時に表示されるトラックのラベル

原版 DirectMusic Producer 5.3.0.900 をCrossOverとUTMのWindows XPで操作した。再生を停止した状態で、横スクロールバーの右矢印を1回ずつ押し、トラック名欄の右端、最初に見える拍線・小節線、実イベントの文字を比較した。矢印1回で画面が動く量と、追従ラベルが揃う罫線の単位は別に扱った。

## 原版の観測

| トラック | 左へ隠れたあとの位置と表示条件 |
| --- | --- |
| Tempo、Chords、Bands | 最初に見える拍線。CrossOverのTempoでは同拍の通常表示が斜体の `101.00`、通過後が斜体の `102.00`。UTMでもTempo、Chords、Bandsが小節内の拍線に揃った。 |
| Segment Trigger | 最初に見える拍線。UTMで `accordion (Heartland)` を第1小節に置くと、文字の末尾だけが残る段階を経て灰色に移った。後続の `fiddle (Heartland)` が最初の拍線を占める位置では旧ラベルが消え、後続の文字も画面外へ出ると `fiddle (Heartland)` が灰色で残った。 |
| TimeSig、Signposts、Grooves、Styles | 最初に見える小節線。CrossOverで第4小節の TimeSig・Signpost・Groove が最初の候補小節になると、そこにある実イベントが表示された。UTMの `heartland` ではGroovesとStylesが最初の拍線を通り過ぎて、小節線まで待った。 |
| Groovesの補足 | `heartland` の第8小節が最初の小節線になったとき、黒い `Fill` の直後に灰色の `(87)` が表示された。レベルを指定しない Fill では直前のGroove Levelが続く。 |
| Lyric、Marker | 左へ出た項目の追従ラベルは出なかった。Lyricは文字の右側が画面内にある間だけ、元の位置で切れて表示された。 |
| Script | 既存の原版の図では1/4のBGPredawnで `TrackTrace` が灰色で残り、罫線に揃った。Scriptが所属拍を単位とする既存調査と合わせ、macOSでは拍線に揃える。 |

長い `BandOneLongCaption` は黒い文字の末尾が残る間、元の位置で切れていた。この末尾まで隠れて初めて灰色になった。次の `Band2` が近づくと灰色の文字をその直前でクリップし、`Band2` 自体は黒で表示した。同じ行の後続項目が最初の候補拍・候補小節を占める場合は、原則として先行項目の追従ラベルを表示しない。Groove Levelを伴わないコマンドは表のとおり例外。

TimeSigは通常のスクロールに加え、空の小節を選んだあと、選択時の拍子が薄いラベルに残る既存の観測を参照した。Tempoの同拍内のCycleや再生中のTransport値も、画面左端のラベルと別に扱った。[横スクロールと拍子の原版調査](../../legacy/windows/docs/analysis/original-gui/seg-03-09-meter-viewport.md) · [TempoとTimeSigの原版調査](../../legacy/windows/docs/analysis/original-gui/seg-09-tempo-timesig.md) · [再生中の横追従](ui-fidelity-uif-04-06-2026-11-13.md) · [Scriptの原版の図と手順](../../legacy/windows/docs/analysis/original-gui/seg-14-script-track.md#メニューからの呼出しと再生)

## 素材と画面

- CrossOverでは別の作業用ボトルに12小節・4/4の `Core.sgp` を用意した。第1小節に長いBand・Lyricと同拍のTempo 2件、第4小節の頭と第3拍、および第8小節に後続項目を置いた。右矢印で第4小節の実イベントをまたぎ、表示左端と次の実イベントが近接する画面を採取した。[CrossOverの連続比較図](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/strip-caption-scroll/crossover/core-crossings.png) · [素材の作成コード](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/strip-caption-scroll/make-fixture.cpp)
- UTMでは既存のQuickStartの `heartland` を使用。Segment Triggerを一時追加し、組み込みの2つのMotifを割り当てて比較した。試験後は編集を破棄し、QuickStartを開き直した。[拍線と小節線の比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/strip-caption-scroll/utm/heartland-steps.png) · [Triggerの黒い文字の末尾](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/strip-caption-scroll/utm/trigger/01-assigned.png) · [Triggerの灰色表示](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/strip-caption-scroll/utm/trigger/02-assigned.png) · [後続Triggerの位置](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/strip-caption-scroll/utm/trigger/successor-01.png) · [Fillに続くGroove Level](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/strip-caption-scroll/utm/trigger/successor-07.png)
- 実行環境は既存の手順による。CrossOverで今回作った参照付きの複合試料と、macOSで保存されたScript付きBGPredawnを直接開く試行では原版がエラーを返した。原版のScriptは既存記録で補った。[CrossOverの起動記録](original-producer-macos-runtime-2026-11-22.md) · [UTMの環境](original-producer-utm-xp-2026-11-23.md)

## macOSへの反映

各トラックの拍子マップから、スクロール位置以降で最初に見える拍線か小節線を求める。元の文字の末尾が残る間は元の時刻の横座標で描く。文字が左へ出たあとは、該当するトラックで先行キャプションを灰色にし、次の実イベントまたはSegmentの末尾で文字をクリップする。Trackのエラー表示、選択色、重なりの斜体、TimeSigのピン留めを考慮した。Lyricは実ラベルの末尾だけが見える段階を保持する。Scriptの絶対時間モードの描画は既存の仕様を使う。[Timelineの実装](../../apps/desktop/src/editors/Timeline.cpp)

修正前後のmacOS arm64 Releaseを起動し、1000 pt幅で同じ試料を右矢印で送った。1,408 tick時点のBandとLyricの末尾、9,152 tick時点での次のBand直前のクリップ、10,560 tick時点での後続拍の優先、12,672 tick時点での先行表示の更新を画面で確認した。別試料ではSegment TriggerとScriptの長いラベルのクリップ、`Fill (15)`、Fillを通過した後の `(15)`、Stylesの小節線への配置を確認した。14,016 tickでは `RoutineTwo` が最初の拍線に灰色で再表示された。Release CTestは157件成功した。[修正前後の比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/strip-caption-scroll/macos/comparison.png) · [Trigger・Script・Fillの確認画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/strip-caption-scroll/macos/groove-fill/13-arrow.png) · [Scriptが隠れた後](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/strip-caption-scroll/macos/groove-fill/script-after.png) · [スクロール位置の記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/strip-caption-scroll/macos/after/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/strip-caption-scroll/ctest.log)
