# R4：Bandの鍵盤範囲・移調・DLSモニター（2026-11-11）

BandのPChannelごとに、DLSを読み込むキーと半音単位の移調を設定できるようにした。Segmentの演奏とMIDI入力の内部モニターが同じBand設定を使う。保存・再読込、ステレオWaveとの同時再生、MIDI／音声書き出しをmacOSで確認した。前段は[Wave文書・配置・書出し](reconstruction-r4-wave-2026-11-11.md)、受入条件は[先行再構築計画](../plans/directmusic-producer-macos-reconstruction-plan.md)に従う。

後続の[長時間書き出しと取消し](reconstruction-r4-audio-export-2026-11-11.md)では、範囲の書き出しを別スレッドへ移した。以下はBandモニター段階の検証記録を保持する。

## 文書と演奏の規則

| 根拠 | 採った規則 |
| --- | --- |
| D：[DMUS_IO_INSTRUMENT](https://learn.microsoft.com/en-us/previous-versions/ms807928%28v%3Dmsdn.10%29)・[DMUS_NOTERANGE](https://learn.microsoft.com/en-us/previous-versions/ms808227%28v%3Dmsdn.10%29) | 128鍵のbit maskと、PChannelのsigned semitoneを別の有効flagで管理する。古い34-byteの`bins`は無関係な編集で伸ばさず、移調を設定したときだけ36 bytes以上にする。既存の後続field・未知bytesは保持する。 |
| D：[DownloadInstrument](https://learn.microsoft.com/en-us/previous-versions/ms809739%28v%3Dmsdn.10%29) | maskと交差するDLS Regionを**丸ごと**利用する。maskに鍵72がなくても、鍵60が指定されていて同じRegionに含まれるなら72は鳴る。MIDI鍵のmuteには使わない。 |
| L：[旧Band codec](../../legacy/windows/src/producer/band.cpp)・[旧MIDI Echo](../../legacy/windows/src/producer/midi_echo.cpp) | Bandの所有とPChannelの経路を参照した。新コードから旧Windows型やソースはinclude／linkしない。 |
| I：Mac版の編集と再生 | All Keys／No Keys、鍵盤drag、Command+click、Propertiesの範囲指定を提供する。全bitが0で有効な割当はRegionを読み込まず、合成音にも置換しない。後続Bandの無効flagは、対応する既存値を上書きしない。 |

Segment所有BandはそのSegmentの履歴へ、独立Bandは自身の履歴へ記録する。Propertiesに`0-35,48,60-84`のような範囲、`all`、`none`を入力できる。鍵盤dragで連続範囲を選び、Command+clickで1鍵を切り替える。drag全体は1回のUndoで戻る。UIでの移調入力は−127〜+127半音、読み込んだnative fieldはsigned 16-bitとして保持する。

同時刻のBand設定を先に適用し、新しく鳴る音符だけを移調する。Note Offは発音時の音高を使う。MIDIの0〜127を外れた音は送信・発音しない。元のSequenceの音符は保持し、SMFでは移調後のNote On／Offを書き出す。生のMIDI入力を記録またはThruするときは受信値を保つ。ポリプレッシャー等のキー番号は移調しない。

停止中の内部モニターはPrimaryのカーソル位置で、再生中は演奏位置で、Bandのprogram・bank・controller・transpose・DLS Regionを選ぶ。異なるPortの同じMIDIチャンネルを別のPChannelとして扱う。入力時のキーを記録し、移調が変わっても対応するvoiceをNote Offで止める。Panicは停止中のカーソルを保つ。

## 実装と自動検査

Debug／Release CTest各**60件成功**、JUCEなしASan＋UBSan **59件成功**。オフライン音声は20件。TSanの`transport_publication`も成功した。実DLS PCMを読むライブvoiceを含め、音声callbackでプラン交換中のnew／deleteが0であることを検査した。

| 追加ケース | 検査した内容 |
| --- | --- |
| `band_keys` | 32-bit境界をまたぐ範囲、穴のあるmask、Region単位の選択、空mask、時刻付き変更、無効flagの保持 |
| `band_transpose` | 旧headerと拡張の保持、Undo／Redo、途中変更とseek、On／Offの音高一致、範囲外音の除外、SMFの移調、440→880 Hz |
| `live_dls` | 停止カーソル・再生・count-inでのBand追従、同じMIDIチャンネル番号の別Port、PCM発音、Note Off、Panic、raw capture、プラン交換 |
| `live_fifo` | 発音しないOnも含む同音連打のNote Off対応、容量超過の計数と消音、Panicからの回復 |

## macOS上の操作・再生・保存

Apple M1 Pro、macOS 15.6.1。証拠は`local/evidence/r4-band-monitor/`。先行DLS編集の保存物と先行Waveのステレオ素材をコピーし、以下はその作業コピーで操作した。旧Windows原本と先行検証の保存物は変更していない。

1. Segment所有Bandを開き、DLS Program 42の割当を保ってPChannel 33、Download Keys 60、Transpose +12に変更した。PropertiesのUndo／Redo、再読込後の値を確認した。鍵盤dragで48〜60、Command+clickで54を除外し、各操作を1回ずつUndoして保存値60へ戻した。
2. 元の音符60をPChannel 33へ移し、同じSegmentに1秒のステレオWaveを配置してProjectを保存した。保存されたBandはtick 192から有効。停止中に別プロセスの仮想入力から`90 3c 64`を送り、境界前は既定合成音、境界後はDLS PCMで鳴った。別Portでは同じ入力が再び既定合成音となり、DLS frame数は増えなかった。
3. Note Off、Panic、入力機器の切断で最後のcallbackのpeakが0になった。修正後にPanicからカーソルを動かさず再入力し、DLSの再発音も確認した。停止中の試行でWave framesは0、モニター・入力・録音queueのdropは0。
4. 先頭からの再生でDLS 51,840 frames、Wave 48,000 framesを観測した。仮想出力に届いた唯一の音符対は72のOn／Offで、約0.999秒。GUIからSMFを書き出し、独立解析でport 2（画面Port 3）、tick 192／1,728、音高72を確認した。保存Segmentの音符は60、Bandのmaskはbit 60だけ、移調は+12のままだった。
5. Releaseの別プロセスでProjectを再読込し、実Core Audio上でStop→再演奏→Stop。DLS framesは21,904→48,416、Wave framesは24,783→54,174、両Stop後peak 0。0〜3,072 ticksを48 kHzのステレオWAVへ書き出し、DLSの補間・loop・EG1、Waveの左右PCM、PChannelのpan・volumeから独立計算した**192,000 sample**との最大差はint16で1だった。

`independent-audit.json`は保存RIFF、所有GUID、SMF、Core MIDI送信結果と書き出しPCMの照合。各ファイルのSHA-256も記録した。`combined-release-audio.json`は実callbackの別々のDLS／Wave counterを記録。`03-…`〜`16-…`はモニターの段階別観測。`core-midi-regression.json`では仮想機器の入力・出力・録音・切断／再接続の22項目が成功し、drop・残留鍵は0だった。

Releaseの短時間負荷は48 kHz／256 frames、8 tracks／64 sine voices、実測10.005秒・1,876 callbacks、4 edits、締切超過0、最大0.409 ms。これは従来の合成音の回帰。複数サンプル・Waveの最終負荷、物理MIDI機器、音響録音・system loopback・聴取、原版との動的比較は含まない。

## 残る範囲

モニターは64 voices／128 PChannels／256保持キーで、経路切替・プラン交換時はライブvoiceを消音する。編集をまたいで押し続けた鍵を再発音するには打鍵し直す。DLSの未対応articulation・原版GM音源は従来どおり。Style所有BandはR5の文書編集と一緒に実装する。

この検証でS3のDLS＋Wave配置・保存・復元・演奏が同じProjectで通った。Region／PCM／loopの編集から始める一連の受入はR7でも再実行する。残るWave操作、長時間書き出しと取消し、R2の操作回帰、R3のsecondary／Transition、R0の実音照合、R5〜R7は引き続き実施する。
