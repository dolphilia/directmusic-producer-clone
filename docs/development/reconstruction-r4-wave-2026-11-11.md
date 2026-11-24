# R4：Wave文書・配置・音声書出し（2026-11-11）

状態：Wave文書の新規作成／WAV取込み、mono／stereo波形・sample／loop・trim／scale、独立試聴、Segmentへの配置と配置編集、範囲指定のPCM書出しを接続した。**R4と計画全体は継続中**。Band key range／transpose、MIDI monitorのDLS追従、Waveの残る操作・flags、Band／DLS／Waveの統合S3、R2／R3の残件、R5〜R7は未完了。

前段は[PCM編集・Region管理](reconstruction-r4-pcm-2026-11-11.md)、正本は[先行再構築計画](../plans/directmusic-producer-macos-reconstruction-plan.md)。legacy原本は変更していない。

後続の鍵盤範囲・移調・DLSモニター、DLS＋Waveの統合確認は[Bandモニターの実装記録](reconstruction-r4-band-monitor-2026-11-11.md)を参照する。以下はWave段階での結果を保持する。

## 根拠と時刻

[旧Wave文書契約](../../legacy/windows/docs/analysis/wave-document-contract.md)、[Wave track codec](../../legacy/windows/src/producer/wave_track.cpp)、[Wave document](../../legacy/windows/src/producer/wave_document.cpp)をLとして参照した。旧Windows型・COM・ライブラリへinclude／linkしない。

[MicrosoftのWave item header](https://learn.microsoft.com/de-de/previous-versions/ms808216%28v%3Dmsdn.10%29)で、配置時刻・長さはtrackのclock／music timeに従い、source offsetはreference time、pitchはcent単位であることを確認した。[part header](https://learn.microsoft.com/en-us/previous-versions/ms808217%28v%3Dmsdn.10%29)と[track header](https://learn.microsoft.com/de-de/previous-versions/ms808218%28v%3Dmsdn.10%29)に従い、item／part／trackの音量を0.01 dBで合成する。UI配置、Mac内のvoice配分、補間・mix・export、未対応flagsの補完はI。原版での新たな動的確認ではない。

`wave_track.h`はnative `wavt/wavp/wavi/wave`、Wave track GUID、64-byte以上の`waih`を保持する。clock timeは100 ns、music timeは768 ticks／quarterで保存し、source offsetと混同しない。既存のpadding・reserved・logical time・DX9拡張・reference・未知chunkは、配置編集で書き換えない。現在の配置UIは既知の時刻・offset・duration・volume・pitch・loopを編集する。

## 文書と画面

New Files → Waveは1秒の無音PCMを作る。Generate Toneは明示操作で自作440 Hz PCMへ変更し、1回のUndo／Redoで戻す。Openで単独WAVを取り込む際は、新GUIDの作業文書を作り、元WAVを保存先にしない。WVPとProject所有のWaveは所有文書として開く。新規authoring拡張は`.wvp`、runtime名は`.wav`。

Wave窓には左右別の波形、sample page、PCM範囲選択、trim／scale、試聴・Stop、Insert in Primary、Export PCMを置いた。PCM編集は前段のinteger codecを使う。root keyは既存WSMPとSMPLへ反映するが、既存SMPLのloopは独立の契約として保持する。Waveのroot／fine tuneはsampler metadataであり、固定音声のSegment配置にMIDI音高を割り当てる操作ではない。

Wave sourceをtrimするとき、Project内で参照するSegmentのoffset／loopが新PCM範囲に収まることを採用前に検査する。不正ならWave bytes・dirty・Undo履歴を変えない。**Segmentのoffsetやloopを、source編集と別々の履歴で黙って移動しない**。有効なtrim後も配置値は編集後のPCMに対する指定値のままである。外部Projectの参照まで検査したとの意味ではない。

Insert in Primaryは選択frame範囲をGUID参照で配置し、必要ならWave trackを作る。新規trackはclock time、既存music-time trackは元の単位を保つ。末尾への挿入で必要ならSegment長を延ばす。Wave trackの子窓とTimeline stripから配置を開き、位置・長さ・source offset・音量・pitch・inclusive loop endを編集する。保存・履歴の所有者はSegmentである。

Save Asで所有Waveのpathが変わってもGUIDは保ち、次のProject保存でfile参照とruntime名を更新する。新規配置はGUIDのみを持ち、別の同名Waveへ置換しない。既存filename-only参照のSave As追従や、runtime folder一式のexportまでは完了していない。

## 再生と書出し

8／16-bit integer PCMをmono／stereoの不変bufferへ変換する。Wave clip間でPCMを共有し、既存の64-voice score poolでMIDI／DLSと同じTransport・loop・seek・境界Stop・再生中プラン更新を使う。Waveのseekはcheckpointからsource phaseを復元し、音声threadで確保・破棄しない。Waveの配置／chaseをMIDI Note Onへ変換しない。

clock-time配置は文書tempo変更で移動せず、music-time配置はTempoMapへ従う。現在のmaster speedは配置intervalを変え、PCM pitchを変えないI。item pitchはsource再生率をcentで変える。PChannelのvolume／expression／panをmixへ適用する。左右を平均せず、既存mixと同じpan係数・soft limitを通す。このmixを原版の音響特性の一致とは呼ばない。

Wave documentの試聴ではWSMP loopを使える。Segmentはitem自身のloop endpointsを使い、Wave側のsampler loopとは別である。0／0のitem endpointsでは配置音声をloopせず、PCM末尾または指定durationで終わる。明示loopはinclusive endまで再生する。

Wave窓のExport PCMは、選択した元PCM frameを元channel数・bit depthのまま書き出す。File → Export Audio（Command+Option+E）は指定tick範囲を**1回のtimeline**として48／44.1／96 kHz、stereo 16-bit PCMへrenderする。Transport speed・count-in・repeat countは含めない。開始位置をseekしてMIDI／DLS／Waveをchaseし、指定範囲だけを出力する。Save AsはCommand+Option+S、Save Projectは従来どおりCommand+Shift+S。

## 検査

Debug／ReleaseのCTestは各**56件成功**、JUCEなしASan＋UBSanは**55件成功**。音声のオフラインは16件。最終候補のTSan `transport_publication`も成功。共有stereo WaveのPCMを実際に読ませ、Wave／MIDIプランの交換・retirement・MIDI sinkを含むcallback上のnew／delete 0を確認した。

| 追加ケース | 確認 |
| --- | --- |
| wave_document | 元WAV保持・新identity、WSMP／SMPL root、未知metadata、Project保存・再読込、参照offset／loopを壊すtrimのrollback |
| wave_track | clock／music time、独立PChannel、header拡張・padding・logical time・参照保持、配置・削除・Undo／Redo、不正参照の拒否 |
| wave_resolver | GUID・相対filename、missing／ambiguous／mismatched identity、共有stereo PCM、track／part音量 |
| wave_render | sample単位のonset／duration、左右別PCM、seek／loop／Stop、WaveがMIDI音符を送らないこと、DLS／Wave別frame counter |
| wave_music_time | 途中tempo変更とclock timeの分離、master speed、source範囲検査、+1,200 centsで440→880 Hz（0.1 Hz以内） |
| wave_export | 同じMIDI＋stereo Waveの連続renderと、範囲seek後のexportを全sample照合（1 LSB以内）、format・frame数・範囲・repeat誤指定の拒否 |

## 実画面・独立解析・Core Audio

`local/evidence/r4-wave/`に自作の48 kHz／stereo PCM（左440 Hz・右660 Hz）とGUI保存物を置いた。

1. Wave Host Segmentを作り、WAVを作業文書へimport。Wave root 67、WSMP loop start 1,000／length 4,000を編集し、独立試聴。
2. Primaryへ配置し、開始0.1秒、source offset 0.05秒、duration 0.7秒、−6 dB、item loop 1,000〜3,000 inclusiveへ編集。1回のUndoで全配置値が戻り、Redoで復元することを確認。
3. Project保存・終了・別起動で復元。GUIのExport Audioで0〜1,536 ticks（1秒）を出力。WaveをStereo.wvpへSave AsしてProject参照も保存。Wave窓から2,400〜7,200 framesをExport PCM。
4. 配置済みsourceを2,000 framesへtrimしようとすると、既存offsetが範囲外になるため拒否されることを実画面で確認。Waveは48,000 framesのまま、Projectにも変更印は付かなかった。
5. New Files → WaveでFactory Toneを作りGenerate Tone。保存後のUndoで48,000 sampleがすべて無音になることを独立読取し、その保存物を保持。Redo・Project保存後は約440 HzのPCMへ戻ることを確認。

production codecを使わない`audit.py`でRIFFを読取り、PCM取込みの全bytes、2,400〜7,200 framesのraw export、GUID参照・Save As後のProject名、loop・時刻・source identityを検査した。GUIのtimeline exportは**左右96,000 sampleすべて**を独立したsource位置・loop・gain・pan・mix計算と照合し、int16誤差0だった。Releaseの別プロセスでの384〜1,152 ticksのexportも、GUI出力の該当24,000 framesと全bytes一致した。結果は`independent-wave-audit.json`。

最終ProjectのRelease再読込では、Wave trackから実Core Audio callbackへPCMを渡したframe数が21,007→45,598へ増加し、途中Stop／再演奏に成功。Wave単独の試聴では25,295→54,686 frames。両経路ともDLS frames 0、両Stop後peak 0、errorなしだった。`final-reopened-audio-release.json`／`audition-audio-release.json`と再読込画像に記録。DLSの前段Projectも別途演奏し、DLS frames 22,928→49,440／Wave frames 0で成功した。

`--require-dls`は現在DLS sampler専用counterを必須とする。Wave追加後に、WaveだけのPCMをDLS成功と数えない。Waveは`--require-waves`、両者を問わないPCMは`--require-pcm`。`--wave-audition-probe`はPrimaryを使わないWave試聴を検査する。これらは音響録音・system loopback・原版の音色比較ではない。

## 制限と続く作業

Wave playback／画面はmono／stereoの8／16-bit integer PCMが対象。圧縮・float・24-bit、streaming、variation選択／locks／randomization／一部invalidation flagsは未実装で、未知payloadは保持し近似範囲を通知する。直接のstrip drag／resize、Wave event clipboard／part追加、音楽上のlogical ownershipの専用UI、DLS WaveからWave文書へのUI変換等も残る。

現在のaudio exportは64 MiB以内をforegroundで作る。長時間のstreaming export、進捗・取消し・UI応答性、全DSP、64 Wave voicesの最終負荷、統合S3／R7の受入は別に実装・検査する。今回の短い回帰負荷は10秒指定・実測9.904秒、48 kHz／256 frames、8 Sequence tracks／64 sine voices、1,857 callbacks、475,392 frames、4 edits／1 loop、callback締切超過0、最大0.429 msで成功した。`performance-10s-release.json`に記録した従来のsine workloadであり、Wave全負荷やR7の最終10分負荷の代用にはしない。

次はBand key range／transpose、MIDI monitorのDLS追従と残るR4操作へ進む。R2 UI回帰、R3 secondary／Transition、R0実音、R5〜R7を残したまま計画を継続する。
