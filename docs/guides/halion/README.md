# ProducerでHALionを使いこなす

macOS版DirectMusic Producerで、HALion 7やHALion Sonic 7を1台の標準音源に設定し、最大16パートで曲を作るためのガイドです。ピアノとドラムから始め、別の音色、曲中のBand切替、音量・パン、内蔵リバーブの順に加えます。

初めて使うときは [初期設定](setup.md) → [最初の1曲](first-song.md) の順に進みます。すでに音が鳴る場合は、目的の章から始められます。

| やりたいこと | 手順 |
| --- | --- |
| 既定のSoundFontからHALionに切り替える。エディターを開く | [初期設定](setup.md) |
| 新規Projectでピアノとドラムを鳴らして保存する | [最初の1曲](first-song.md) |
| BandとSequenceから音色を検索する。単体Program、奏法、音符ごとの音量・パンを扱う | [音色の選び方](sounds.md) |
| 曲中で音色を切り替える。準備時間と保持音を調整する | [編曲と再生](arrange.md) |
| 音量・パン・Expressionを演奏に合わせて変える | [ミックスと演奏表現](mix.md) |
| パートごとにリバーブを送る。曲中で共有エフェクトを動かす | [内蔵エフェクト](effects.md) |
| SonicをGM Modeで使い、独自の音色名を選ぶ | [HALion Sonic 7の設定](sonic.md) |
| 別起動・別のMacで編集を続ける。WAVやMIDIに書き出す | [保存・移行・書き出し](save-export.md) |
| 鳴らない、違う音が鳴る、途中から始めると音が変わる | [症状別の復旧](troubleshooting.md) |

## HALion 7とHALion Sonic 7

| Producerから使う機能 | HALion 7 | HALion Sonic 7 |
| --- | --- | --- |
| Projectの標準VST3音源 | 1台でPChannel 1〜16 | 1台でPChannel 1〜16 |
| GMピアノ・ドラム | HALionの工場Programを選択 | GM ModeのMultiとGM名の登録を使用 |
| 工場コンテンツからGM外の音色を選択 | Producerで検索・分類・ライブラリを使って選択 | Sonic側でGM番号を割り当てて名前を登録するか、単体Programを用意 |
| 再生準備と曲中の音色変更 | 先読みしたSlotへ切替。A側の出力配線を切替先のB Slotへ継承 | 準備済みのGM Multiを再利用。空きSlotがあり、追加出力を設定していない場合は先読み。全Slot使用時や追加出力を使う場合は、鍵盤とペダル解除後の休符で準備。単体Programは同一Segment・同一パートで共通 |
| エディターとラック全体のMulti | 表示メニューから開閉。プラグイン音源画面からMultiの読み書き | 同じ |
| パート別ミックス | CC7・10・11とAUX Send。ProducerのWAVで実測 | 同じ工場MIDI割り当て。確認範囲はSonicの章を参照 |
| 名前で公開VST3パラメーターを登録 | HALion Automation… を使用。Slot音量と共有Reverb Mixの記録・再演奏を確認 | 同じ。S1 Volumeと共有Reverb Mixの記録・再演奏を確認 |
| 追加出力と分割WAV | Master、ドラム用Out 2、共有AUX用Out 3で確認。LayerとZoneの個別出力も確認 | HS MainとHS Out 2で確認 |
| 名前付き奏法とNote Expression | MIDIキー・CCで奏法名を登録。音符ごとの音量・パンを編集・再生 | 同じ。両製品でBand切替、途中再生、ループとWAVを確認 |

工場音色をProducerで検索して選ぶ場合はHALion 7を使います。Sonic 7で使い慣れたGM Multiがある場合は、用意済みの音色番号と名前を活用できます。両製品とも公開パラメーターをProducerで選び、演奏中に操作できます。[拡張Releaseの統合検証](../../development/halion-expansion-release-acceptance-2026-12-08.md) · [追加出力の検証](../../development/halion-expansion-output-buses-2026-12-08.md) · [奏法の検証](../../development/halion-expansion-sequence-articulations-2026-12-08.md) · [Note Expressionの検証](../../development/halion-expansion-note-expression-2026-12-08.md)

このガイドは2026-12-08のmacOS版Releaseと、HALion 7／HALion Sonic 7のVST3 7.5.10.1206で照合しました。製品画面の操作、Core AudioとWAVの測定、取扱説明書を根拠とした手順は検証記録から確認できます。[利用ガイドの検証](../../development/halion-guide-verification-2026-12-08.md)
