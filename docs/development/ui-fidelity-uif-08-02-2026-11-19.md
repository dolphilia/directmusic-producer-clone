# UIF-08-02　StylePlayerの素材あり起動と初期状態

macOS Releaseの1280／900 ptで、素材のあるProjectからStylePlayerを開いた。新規作成時のSong、12小節、独立したIntro／Endの初期オンを修正受入した。開いただけの時点では演奏せず、Compose & Playで本体のTransportが動き、24.000秒で自然終了した。UI14のStylePlayer実機資料は4/54図を目視した。[独立照合結果](../../local/evidence/ui-fidelity/UIF-08-02/verification.json)

## 原版の4図と素材

O。DirectMusic Producerの配布版StylePlayerの実機図は各247×437 px。図02はRock I／Boogie／Default、停止表示と有効なMotif 4件。図91と92は別起動直後のShuffle／Funk parallel／Defaultで、Play操作なしに進捗が増え、Motif 4枠はNo Motif。図93は自然終了してStopが灰色、進捗0。両起動のShapeはSong、Lengthは12、IntroとEndはオン。本文には初回のPlay前の発音と、2回目の進捗565から3,392への増加が記録されている。実機本文、配布資料の記述、4図のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` の収録物と一致した。[原版の起動と自動試聴](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#起動自動再生配置) · [4図の一覧](../../local/evidence/ui-fidelity/UIF-08-02/reference/overview.png)

L・D。R7のS4照合で使ったProjectを素材とし、各幅に7ファイルを複製した。ProjectはRelative Style.stp、Chordmap1.cdp、Harmony PCM.dlp、3つのSegmentを相対参照する。原版の比較元はStyle 187件・ChordMap 27件の配布構成。Macの比較素材はS4の合成素材で、原版の起動録音はcheckout外にある。[S4の来歴](reconstruction-r7-s4-2026-11-12.md) · [複製手順](../../local/evidence/ui-fidelity/UIF-08-02/setup.py)

## 起動と手動試聴

L。1280 ptの基準版はAdd-InsのStylePlayerから作成ダイアログを開き、Relative Style、Default Band、ChordMap None、Rising、4小節、Embellishments Noneを表示した。開いた後の約52秒の計測区間でTransportは始動せず、DLS／非ゼロ出力は0だった。[基準版の表示](../../local/evidence/ui-fidelity/UIF-08-02/baseline/wide-initial.txt) · [待機中のcallback](../../local/evidence/ui-fidelity/UIF-08-02/baseline/wide-idle.json)

L。両幅でAdd-Insから同じ570×460 ptのモーダルを開き、Song、12小節、IntroとEndのオン、Relative Style、Default Band、Seed 0を確認した。レシピなしの新規作成にこの初期値を適用し、IntroとEndを個別に切り替えられるようにした。両幅でTabがMeasures → Intro → End → Variationの順に進んだ。本文とボタンは900 ptでも収まった。初期のChordMapはNoneで、比較ではChordmap1を手動選択した。初期表示から選択後まで1280 ptで約15.4秒、900 ptで約3.0秒のcallbackが進み、どちらもTransport起動、DLS／非ゼロ出力は0だった。[900 ptの初期画面](../../local/evidence/ui-fidelity/UIF-08-02/narrow-initial.jpg) · [900 ptでEndにフォーカス](../../local/evidence/ui-fidelity/UIF-08-02/narrow-focus-end.txt) · [ChordMap選択後](../../local/evidence/ui-fidelity/UIF-08-02/narrow-map-choice.txt)

L。両幅で一時Segment名を入力してCompose & Playを選ぶと、S4のStyleに装飾専用Patternがない旨と通常Patternへの代替が通知された。本体のTransportでStopが有効になり、経過表示が進んだ。48 kHz／256 framesのCore Audio callbackでDLS出力を確認した。ループ0、36,864 ticks、24.000秒で自然終了し、DLSフレームは両幅192,000だった。停止後は本体のPlayが有効に戻った。[900 ptの代替通知](../../local/evidence/ui-fidelity/UIF-08-02/narrow-compose-notice.txt) · [演奏中](../../local/evidence/ui-fidelity/UIF-08-02/narrow-playing.txt) · [自然終了](../../local/evidence/ui-fidelity/UIF-08-02/narrow-ended.txt) · [callbackの時系列](../../local/evidence/ui-fidelity/UIF-08-02/narrow-transport-trace.jsonl)

## 保存値と保留

L。保存済みRelative Style ArrangementからRecomposeを開き、Rising、12小節、Seed 321、Chordmap1、Externalのテンプレート、Variation 2、Intro／Endオフが両幅で戻ることを確認した。Cancelで閉じ、Project閉鎖時に一時生成を破棄した。入力と終了後の各7ファイルは内容と更新時刻が一致した。macOS Debug／ReleaseのCTestは各147/147件成功した。[保存済み設定](../../local/evidence/ui-fidelity/UIF-08-02/narrow-saved-recipe.txt) · [保存物と音声の照合](../../local/evidence/ui-fidelity/UIF-08-02/verify.py) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-02/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-02/ctest-release.log)

原版の独立ウィンドウと起動時の自動試聴、専用のPlay／Stop・進捗・4枠のMotif試聴、StyleとChordMapの自動選択、配布素材と音響録音の直接比較は保留。今回の再生確認は本体のTransportとCore Audio callback。次はStyle／ChordMap／Shapeの候補表示とEscapeを照合する。[資料台帳](../plans/macos-original-gui-source-register.md)
