# R3：SMFとSegmentの往復（2026-11-11）

後続：[Core MIDI・録音の実装記録](reconstruction-r3-core-midi-2026-11-11.md)で機器・基本録音を接続した。以下の件数と未着手の記述はSMF実装時点の記録。

状態：SMF取り込み・編集・native保存・MIDI再書き出しを接続した。R3-03のうちCore MIDI機器選択、input／echo／record／output、仮想機器・再接続は未着手。SMFの成立をR3-03全体や計画全体の完了にしない。

前段は[Transport記録](reconstruction-r3-2026-11-11.md)、正本は[先行再構築計画](../plans/directmusic-producer-macos-reconstruction-plan.md)。採用スタック・依存方向・RIFFを正本にする方針は変更していない。

## 実装と変換規則

`modules/formats`へJUCEに依存しないSMF codecとSegment変換を追加した。File → Import MIDI File（Command+I）、Openの`.mid`／`.midi`、Export MIDI File（Command+Shift+E）から同じ変換を使う。取り込みは新しいGUIDを持つ未保存Segmentとなり、元のMIDIを上書きしない。通常Saveは`.sgp`、MIDI Exportは別ファイルへの原子的な書き出しで、文書のdirty・履歴・保存先を変更しない。

| 対象 | 現在の扱い |
| --- | --- |
| codec | format 0／1／2、PPQ／SMPTEの構造を保持。big endian、4-byte VLQ、running status、F0／F7、任意meta、header拡張、未知chunk、EOTを境界検査付きで読み書きする |
| native変換 | format 0／1のPPQを768 clocks/quarterへ丸める。format 2の独立PatternとSMPTEは音楽時刻への契約が未接続なので明示拒否する |
| Note | port・channel・keyごとにFIFOでOn／Offを対応付け、on側のSequenceへ置く。release velocityはrecord拡張で保持。trackを跨いだOn／Offも、丸める前の時刻順で対応付ける |
| 境界例 | 1 clock未満の音符は1へ延長して通知。未完のNote Onは元track末尾で閉じて通知。対応しないOffはraw MIDI eventとして保持する |
| Port | MIDI Port×16＋MIDI channelを内部PChannelとする。PChannel 1と33等をmodulo 16だけで重ねない。SMFへの書出しはport metaも生成。4095を超える内部PChannelはSMF範囲外として拒否する |
| CC・bend・pressure | CC、pitch bend、channel pressureをinstant Curveへ変換。key-specific pressureはkeyを失わないraw EVTLへ置く。program changeもraw EVTLへ置く |
| Tempo／拍子 | 全SMF trackから有効な時刻列を集める。同じnative clockへ丸められるeventは元時刻・track・順序の最後を採用。拍子のMIDI clocks/clickとnotated 32ndsも拡張で保持する |
| 歌詞・marker・text・SysEx | 各Sequenceの`smfx`に768 PPQの小さいSMFとして保持。現在はMIDI Exportへ戻す経路。Timeline編集・内蔵音源でのSysEx実行は未接続と通知する |
| MIDI Export | physical onsetを書き出す。logical ownership／offset、Segment Start・loopはProducer文書に残し、演奏を1回分のtimelineとして書き出す。負のpickupを黙ってclipしない |
| Band | 既知の埋込Bandのbank／program／pan／volumeをSequenceより前のMIDI trackへ出す。DLSのsampleはSMFへ埋め込まない。その他の音声・生成trackは含まれないと通知する |
| Curve | rampを最大65,536 stepsでMIDI event列へ離散化し、resetも出す。From Currentは保存済みstartを使う近似として通知する。未知・未対応Curveは成功扱いで捨てず拒否する |

同時刻はport／bank→program→その他control→Note Off→Note Onの順で出す。MIDI Exportのテンポ・拍子は実際の有効trackを使い、複数trackの競合を黙ってすべて混ぜない。

SMF codecは64 MiB、2,000,000 events、1,024 tracksなどの上限を持つ。可読なMIDIを無制限にメモリへ展開する設計ではない。内蔵音源は引き続き64 voices／128 distinct PChannelsの合成音・PCM経路であり、GM音色の再現はR4の音源割当へ進める。

## Mac独自の保持情報

原版形式と偽らないよう、次をIとして記録する。

- imported EVTLはstride 28。先頭20 bytesは既存Sequence record、追加bytes 20〜23が`mN1 `、24がrelease velocity。移動・長さ変更・copy/paste時にもrecord拡張として運ぶ。新規音符でこのtagがないものはOff velocity 0で出す。
- imported Time Sigはstride 12。既存8 bytesの後、`mS`、MIDI clocks/click、notated 32nds/quarterを置く。
- Sequenceの`smfx`はmeta・SysEx・元track末尾の保持用SMF。rootの任意`smfh`は元header拡張・未知chunkの保持用。これらは原版での解釈・保存保持を動的確認したものではない。

原版由来の未知record・chunkを一括でこの形式へ書き換えない。新規importでだけ生成し、既存のnative入力は既知fieldと元拡張を保持する。

## 検査結果

Debug／Releaseは各**33件成功**。JUCEなしcoreとAddressSanitizer＋UndefinedBehaviorSanitizerのcoreは各**32件成功**。Mac構成だけで、固定版JUCEの別SMF parser／writerとの相互読込を行う。

| 追加ケース | 検査 |
| --- | --- |
| smf_codec | 手書き52-byte SMFのrunning status、VLQ、release velocity。meta／SysEx／header拡張／未知chunk、format 2／SMPTEのcodec保持、PPQ overflow |
| smf_malformed | 全prefix切断、status不正、division、event順、未対応のnative timing。固定seedで5,000回のbit変異を解析し、読めた入力は再encode／decodeする |
| smf_native | port→PChannel、音符・control、release velocity・meter付加情報・歌詞・SysEx・program、編集／Undo、clipboard stride拡張、3往復してもlength・空trackが増えないこと、丸めで順序が接近するtrack間のOn／Off |
| smf_export | 新規nativeからBand・複数PChannel・ramp／resetを書き出して再import・offline発音。拒否される負のpickupでも元文書が不変 |
| smf_juce（Mac） | 生成したSMFをJUCE側で読み、Note On／Off・歌詞・SysExを数える。JUCEが再出力したSMFも独自codecで読む |

All Sound Off（CC120）、Reset All Controllers（CC121）、All Notes Off（CC123）も内蔵音源へ追加し、sustain中の停止・解放をcontroller_renderで検査した。Resetはexpression／pitch bend／sustainを戻し、volume／panを勝手に変えない。

初回のsanitizer実行で、export時の一時TempoMap参照がscopeを越える問題を検出した。named objectへ変え、同じ全検査が通ることを確認。失敗ログは`local/evidence/r3-midi/asan-before-scope-fix.log`へ保存した。解析器の成功を自己codecのroundtripだけで判定しない。

## GUI・保存物・実callback

新規の[自作fixture](../../tests/fixtures/smf/README.md)を使用した。原版ファイルや外部楽曲は変更していない。

1. 通常起動で`PortsAndControls.mid`を読み、内蔵音源の適用範囲・program／pressure・text／SysExの未接続範囲が説明されることを確認。
2. Projectを`local/evidence/r3-midi/MidiImport.pro`へ保存。子文書`PortsAndControls.sgp`を作成し、dirty表示が消えることを確認。
3. MIDI Exportを`Exported.mid`へ実行。音符選択でpitch 60、velocity 100、PChannel 37、duration 768、start 1:1:0を確認。
4. durationを384へ変更して`Edited.mid`へexport。Propertiesを隠して文書Undoを行い、再表示でduration 768、dirtyなしへ戻ることを確認。保存済みnativeを変更せず通常終了。
5. production codecをimportしないPythonの`struct`／VLQ解析で、実際のGUI保存物を独立確認。native length 1537、1 note、6 curves、raw program／poly pressure、release velocity 23。`Exported.mid`のOff=768、`Edited.mid`のOff=384で、port／channel、歌詞「歌」、SysEx、3/8・36 clocks/clickが残ることを確認。`gui-file-audit.json`へ記録。
6. 保存したProjectを別のReleaseプロセスで再読込し、内蔵音源のCore Audio出力・Stop・再開を確認。

Debugの直接import probeは48 kHz、264 callbacks／135,168 frames、非ゼロ25,806→49,431 frames、peak 0.0750237、2回のStop後peak 0、errorなし。ReleaseのProject再読込は239 callbacks／122,368 frames、非ゼロ25,294→49,450、同peak、Stop後0、errorなし。`import-audio-debug.json`／`reopened-audio-release.json`に記録した。

これは実Core Audio callback上の生成出力であり、音響録音・system loopback・Core MIDI送受信・元の音色との一致の検査ではない。

## 次の工程

Core MIDIの機器列挙・選択、input／echo／record／output、仮想endpoint、disconnect／reconnect／Panicを実装する。raw program／pressureや保持したSysExを実機へ出す対応範囲も明示する。Options、secondary／Transition、R2の残る操作回帰、R0の実音録音、R4〜R7も未完了。

## 参照

- [MIDI Association：Standard MIDI Files](https://midi.org/standard-midi-files) — SMF資料の公式入口。codecの全仕様適合証明ではない。
- [JUCE 9の固定ソース](../../third_party/JUCE/modules/juce_audio_basics/midi/juce_MidiFile.cpp) — runtimeの別SMF実装との相互確認。
- [旧Windows MIDI import](../../legacy/windows/src/producer/midi_import.cpp) — Lとして参照。旧Win32型や旧ライブラリを新コードへinclude・linkしていない。
