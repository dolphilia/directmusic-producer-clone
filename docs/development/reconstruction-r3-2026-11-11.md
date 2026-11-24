# R3：Transportの実装・検証（2026-11-11）

状態：実装継続中。primaryと編集窓の独立、seek chase、loop、境界Stop、速度・Current Tempo、メトロノーム・count-in、再生中の文書更新を実装した。MIDI／SMF、secondary／Transition、R2の残るUI回帰、実音の録音照合は未完了。R3全体やR0〜R7の完了記録ではない。

前段は[R2記録](reconstruction-r2-2026-11-11.md)、受入条件の正本は[再構築計画](../plans/directmusic-producer-macos-reconstruction-plan.md)。

## 根拠と今回の動作

旧資料の[primary選択](../../legacy/windows/docs/analysis/ui-transport-primary-2026-11-09.md)、[登録とProject所有](../../legacy/windows/docs/analysis/ui-transport-registration-2026-11-09.md)、[速度](../../legacy/windows/docs/analysis/ui-transport-tempo-2026-10-10.md)、[メトロノーム](../../legacy/windows/docs/analysis/ui-transport-metronome-2026-10-11.md)を参照した。これらは原版観測の記述を含む過去の再構築記録であり、現在のMac版で原版を実行・比較した証拠ではない（O/L）。以下のMac実装と発音方式はIを含む。

| 対象 | 現在の動作 |
| --- | --- |
| 編集対象 | 内部窓・Tree・Propertiesの選択。Transportの選択とは別に保持する |
| Transport選択 | Segmentのみ。初回Segmentを自動選択。No primaryを明示選択できる。再生中に次のSegmentを選択しても、演奏中の所有者・TempoはStopまで維持し、次のPlayで採用する |
| 窓close | 文書・primary・演奏sessionを保持。再度開いた窓にcursorを戻す。Project交換・終了では再生を解放する |
| Play | 停止中は選択Segmentのcursorから、Play From Startは保存済みsegh.startから開始する |
| 長い発音の途中再生 | 既に始まった音符、sustain、CC、pitch bend、sample phaseとenvelopeを復元する |
| Loop | 保存済みloopStart／loopEnd／repeatsを使用。loopEnd=0はSegment末尾、repeatsは追加反復回数、UINT32_MAXは無限。有限反復の後はoutroへ進む |
| Stop | 即時は15 msのrelease、Panicは即時消音。Beat／Barは次の拍／小節境界。loopで切られる境界はloop端で停止する |
| 速度 | 25〜400%。Current Tempoの入力も同じruntime倍率へ変換する。Tempo Trackと保存bytesは変更しない |
| メトロノーム | 拍子・Tempoに追従する合成click。強拍1.5 kHz／他拍1 kHz、25 msの減衰。原版の打楽器音色の再現ではない |
| Count-in | UIはNone／1 bar／2 bars。開始位置のTempoと拍子で数え、その間は曲位置と音符を進めない。全Playback対象。Stopで待機とclickを取り消す |

loopに入る際は、境界を越えたvoiceを解放してloop開始位置をchaseする。原版の全Track別の持続・secondary規則を復元したという意味ではない。現在は単一primaryのみで、Transition、Motif等のsecondaryは後続。

初期登録の自動選択、25〜400%の速度範囲、直接入力できるCurrent Tempo、合成click、session内だけのOptionsはMac版の仮仕様。原版記録の全component登録、Alternate Tempoの1〜10000%・専用dialog、打楽器PChannel・Record Only・設定sidecarまでの再現は未完了。

## 音声スレッドと寿命

`RenderPlan::compile`でsample時刻、拍境界、256 eventsごとのchase checkpointを非実時間側で作る。seekで先頭から全曲を走査せず、直前checkpointから復元する。描画timerを発音時計には使わない。

文書編集・Undo／Redo・速度変更は新しいimmutable planを作り、atomicのpending pointerをblock境界で採用する。採用済みgenerationのacknowledgementを受けてから、UI側で古いplanを破棄する。audio callbackでvectorの確保・plan破棄・mutex取得を行わない。デバイス再初期化時だけ、callbackが停止した状態でplanを置換する。

同じSegmentの更新は音楽位置と演奏状態を引き継ぎ、新しいscoreからvoiceをchaseする。無編集音声のbit一致や、楽器差し替えを含む無clickのcrossfadeまで保証する方式ではない。

10秒の実機試験で、loop終端とplan更新が同じblock境界に重なると停止する問題を発見した。旧planのloop／Stopを解決してから位置を移すよう修正し、正確な終端frameでの更新を回帰試験へ加えた。count-inの途中停止で、まだ鳴らしていないchased voiceのreleaseが出る問題も検査して修正した。

## 確認した結果

Debug／Release／JUCEなしcoreのCTestは各**28件成功**。R2の23件に次の5ケースを追加した。

| ケース | 判定 |
| --- | --- |
| transport_seek | sustain付きloop PCMと600個以上のCC・pitch bendでcheckpointを跨ぎ、途中再生を連続再生の同じsample範囲と比較。差2e-5未満、release済み音符とSegment末尾は無音 |
| transport_loop | 有限2回の反復・outro、無限反復、Panic、outro位置からの開始 |
| transport_boundary | 拍・小節・3/8・loop切断端でのStop |
| transport_publication | 速度更新時の位置継続、停止中の更新、primary交換、正確なloop終端での更新、500回の並行publish／start／Stop。callback側のnew／deleteは0回 |
| transport_metronome | count-inの間は曲位置0、拍click、演奏への遷移、待機中Stop、chased長音の待機取消し時の無音、Options／速度変更中のcount-in継続 |

`transport_publication`は独立した`build/core-tsan`でThreadSanitizerも通過した。これはテストで実行した並行経路の検査であり、全デバイス・全UI経路の無競合保証ではない。

最終GUI回帰では、Melody 100 BPMの演奏中にNext Segmentを選び、一覧だけNext Segment、状態欄はPlaying Melody・Next: Next Segment、Current Tempoは100のままを確認。Bar Stop後にNext Segment・120 BPMへ移り、次のPlayがNext Segmentを開始した。その窓を閉じても時計が進む。No primaryの予約選択でも演奏を保ち、Panic後はNo primary・Play無効になった。Next Segmentは空のSegmentであり、この確認は所有者・clock・Tempoの確認。音符を持つ2文書の出音比較は別に残る。

PropertiesのRepeat CountにfocusがあるままtoolbarのPlay From Startも操作できた。文字欄のSpace／Escapeは編集用のまま、toolbarの再生／Panicは操作できるよう分けた。

CC laneはcurveの時間範囲全体ではなく、描いた線までの距離で選ぶよう修正。既存rampの同じ時間範囲にある空白へのdouble-clickで別curve（duration 768）が入り、Undo後に元の線をclickするとduration 3072・127→0のcurveを選べることを確認した。

前のGUI回帰では、Melodyをprimaryにして別Segmentを開き、両方の内部窓を順に閉じても演奏を維持した。100→200 BPM、無限loop、閉じた窓の状態でBar Stop→3:1:0、1 barのCount-in表示を確認。演奏中に文書のInitial Tempoを100→150に変えると、200%のCurrent Tempoが300へ追従し、Stopを挟まずloopが続いた。Undoで100へ戻し、検証用の未保存変更を破棄して終了した。

編集済みR2 ProjectのCore Audio probeも成功。MacBook Proのスピーカー、44,100 Hz、244 callbacks／124,928 frames、非ゼロ出力7,275→14,550 frames、peak 0.0720333、2回のStop後peak 0、device errorなし。`local/evidence/r3/audio-debug.json`に保存した。音響録音／system loopbackではない。

最終候補でR2 Projectを再読込したDebug probeも成功。48,000 Hz、266 callbacks／136,192 frames、非ゼロ出力9,020→18,041、2回のStop後peak 0、errorなし。`audio-current-debug.json`と`sequence-current-debug.png`へ保存した。

### 負荷計測

Releaseの短時間試験は、Apple M1 Pro／macOS 15.6.1、48,000 Hz／256 frames、8 Sequence tracks／64 sine voicesで10.004秒・480,256 frames・1,876 callbacks。4回の自動文書編集、loop 1回、終了時も演奏中、callback処理時間の締切超過0、最大0.242 ms（block予算5.333 ms）、peak 0.1267、errorなし。`local/evidence/r3/performance-smoke-release.json`。

10分の基準候補では、実測599.999秒、28,800,256 frames／112,501 callbacks、299回の文書編集（8回ごとのUndo／Redoを含む）、74 loop、終了時演奏中、編集失敗0、callback処理時間の締切超過0、最大0.281 ms、peak 0.1404、device errorなし。`local/evidence/r3/performance-600s-release.json`に保存した。計測中には最終変更の別Debug／coreビルドも実行した。

この候補のappを`local/evidence/r3/performance-candidate/`、実行binaryのSHA-256を`performance-candidate.json`へ保存した（`e2fbbcf476d1c954633f02fc862a22760353a7156db6114531065f5eadf32498`）。この10分結果は、後続のTransport予約選択・count-in更新継続・sample位置の丸め修正・計測timer修正前の基準候補の結果である。全機能を揃えた最終R7候補での負荷受入は別に行う。

基準候補での反復更新には、sample→整数tick→sampleの変換による小さな累積ずれがあった。同じTempo／sample rateではsample位置を直接保持し、速度変更時はtick未満の端数も換算するよう修正。100回連続の同Tempo更新でframeが完全一致することと、速度変更の端数を回帰検査へ追加した。

最終変更後の短時間回帰の1回は、開始timerが遅れ、実再生9.881秒・474,368 framesとなって予定10秒の99%に届かず不合格。`performance-failed-start-timer.json`に保存した。終了timerを実際の試験開始から予約するよう修正し、判定条件を緩めず再実行した。修正後の最終候補は10.000秒・480,000 frames／1,875 callbacks、64 voices、4編集、loop 1回、終了位置3,072 ticks、処理超過0・最大0.249 ms・errorなしで合格。`performance-current-release.json`へ保存した。初回の不十分な短時間probeも`performance-smoke-before-loop-fix.json`で非採用として保持する。

計測はcallback関数の入口〜出力／メーター処理終了を高精度時計で測る。driverのxrun、外部MIDIの遅延、物理音の録音とは区別する。

## 続ける作業

この記録以降、SMF0／1とSegmentの往復は[SMF実装記録](reconstruction-r3-midi-2026-11-11.md)へ進んだ。下記のSMFは当時の残件であり、現在はCore MIDI機器接続へ進む。

- 音符を持つ2文書間の演奏切替、初期登録／他component、secondary／Transition、Options設定保持・専用dialog。
- MIDI機器選択、Core MIDI input／echo／record／output、Panicと再接続、SMF入出力。
- R2のtrack追加・rubber-band／range・Info／group・zoom／小内部窓の交差確認。Loopの保存とruntimeは今回接続したが、R2受入全体の完了扱いにはしない。
- R0の実音録音照合、R4〜R7の各機能と統合・配布。

