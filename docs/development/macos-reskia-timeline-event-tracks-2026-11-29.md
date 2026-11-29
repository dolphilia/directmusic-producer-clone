# 横TimelineのMarker・Lyric・Mute・Parameterと参照イベント

横表示のMarker・Lyric・Mute、Parameter ControlとEcho、Segment Trigger・ScriptとStyle参照のイベントをReskiaに接続した。横表示の背景、残る共通拍線、ドラッグのプレビューと選択矩形、Pattern子ビュー上の境界も対象とした。既存のトラック配置と時刻変換、入力と履歴を使う。[Timelineの描画](../../apps/desktop/src/editors/Timeline.cpp)

通常とReskiaのarm64 ReleaseでCTestは各159件成功。候補の実行ファイルSHA-256は `7ea73a96f18aa1817fcae41d24a4510457f10e542ad33356d8bda1202e9e6a33`。同じ署名済み候補を英語・1280 pt・Retina 2倍のAppKit窓で使い、入力文書の別コピーで両方式を比較した。入力・候補とソースのハッシュ、ドライバーと結果は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-timeline-event-tracks.kUtPlu/` にある。

| 対象 | 実機で照合した操作 |
| --- | --- |
| `Event Track Study.pro` | Markerの上下段を選んでPropertiesを開いた。選択の赤い描画範囲は両方式で一致し、上段は1,136〜1,155物理画素行、下段は1,158〜1,173行。Lyricの「歌詞 A」と時刻を確認した。Muteの折りたたみ・再展開、Mute済みの拍を解除してUndoし、保存操作後のSegment1が入力と全バイト一致した。 |
| `Timed Event Proof.pro` | Segment TriggerのChild PulseとSecondary、Script RoutineのCue Script／SoundとAt Time Stampを通常操作で選んで表示した。 |
| `Param Proof.pro` と `Case.pro` | Velocity Curveの両端0.25000／0.75000とEcho WetDryMixの25.000／55.000を表示した。 |
| `S4 Integration.pro` | Externalを開き、Style参照のRelative Style 4/4をPropertiesで照合した。 |

Reskiaの通常ログに各イベント・曲線と背景を出力し、TempoとTimeSigも個別に確認した。選択したVelocity Curveの7,840画素中、色チャンネル差の最大は7だった。Echo曲線・Muteの字形、参照キャプションには輪郭の差があった。各方式の画像とAXは `*/edit/`、比較した領域とMarkerの画素行は `pixels.json` にある。

## 音声と描画負荷

`Timed Event Proof` を別起動して通常再生した。48 kHzのCore Audioで両方式ともDLS 48,000フレーム、Wave 12,719フレーム、ピーク0.0704420、4秒の自然終了を確認した。Script、ルーティング、外部コールバックの欠落は0件。診断用の範囲書き出しでは、Tempo、和声／Band、Marker／Mute、参照／Script、Parameterの5組が全バイト一致した。比較したtick範囲、各WAVのSHA-256、フレーム数とピークは `offline-verified.json` にある。

Event Track Studyの再生中に水平ズームを5往復した。Sequenceのピアノロールは両方式でJUCE設定を使用し、横Timelineのエディター描画を切り替えた。位置線とAppKitへの提示を除くCanvas描画のp95はJUCEが1.33 ms（155サンプル）、Reskiaが10.59 ms（140サンプル）。外部コールバックとルーティングの欠落は0で、停止後ピークは0だった。増加分は同じ素材で描画範囲と最終合成を検討するときの基準にする。結果は `profile.json`。

空・欠落参照と取消し、曲線編集の保存・別起動、複数選択やドラッグ中の画像、Pattern子ビューの境界、位置線、縦表示、倍率変更と最終出力は台帳に引き継ぐ。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
