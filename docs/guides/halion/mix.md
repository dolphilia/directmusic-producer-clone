# ミックスと演奏表現

## ProducerのHALionミキサーを使う

HALion 7またはHALion Sonic 7を標準音源にしたProjectで、**表示 → HALion ミキサー**を開きます。上段はPChannel 1〜16の音色、Band、音量、パンです。Segmentを開いている場合はカーソル位置、Bandエディターを開いている場合はそのBandが対象です。音量とパンは0〜127で入力するとBandに記録されます。欄の「—」は、そのBandで値を送る指定がないことを表します。

曲中に値を変えるには、Segmentのカーソルを置き、ミキサー下段でPChannel、Sequence Part、CC、値を選んで **CCを設定** を押します。音量、パン、Expression、AUX 1〜4のSendを設定できます。同じ位置のCC点を変更する場合は **既存の点を置換** を選びます。既存のカーブに重なるときはSequenceのCCレーンで編集します。音量・パンの基準値とCCを保存するには、編集したBandまたはSegmentを保存します。

Mute／Soloは **出力の状態** と連動します。**Multi・エフェクト…** で標準音源エディターを開き、共有AUXのエフェクトを設定できます。両製品とも **HALion オートメーション…** から、公開したノブを名前で選んでCCレーンに割り当てられます。[16パートミキサーの検証](../../development/halion-expansion-mixer-2026-12-08.md) · [エフェクトと名前付きオートメーション](effects.md)

## Bandごとの音量とパンを決める

Bandの一覧でPChannel 1の行を選び、プロパティにある **Vol** と **Pan** を有効にします。基準値としてVol 100、Pan 64を入れます。Bandのミキサー格子ではチャンネルのマーカーを左右に動かすとパン、上下に動かすと音量を調整できます。実際に演奏に送る値はプロパティで有効状態ごと確認します。[Bandの格子とプロパティ](../../development/reconstruction-gui-band-editor-2026-11-12.md)

別のBandにVol／Panがあれば、通過時にその値が送られます。区間ごとに基準値を変えるならBand、同じBandの中で動きを描くならSequenceのCCを使います。

## SequenceでCCの変化を描く

1. 対象PChannelのSequence Partを展開し、**CCレーンなし**（No CC Tracks）の位置または既存CC欄を右クリックします。**CCトラックを追加…**（Add New CC Track…）を選びます。
2. 下表の番号を選択してレーンを追加します。CC欄の見出しをダブルクリックして展開し、**カーブを描く**（Draw Curve）で変化を描きます。既存の曲線を選んでF11を押すと値やResetを調整できます。
3. 第1小節と第3小節の直前で異なる値にします。まず1種類だけ変えて再生し、元のWAVと比較します。次のBandで値が再送される場合は、そのBandの設定とCCの位置を確認します。[CCレーンの操作](../../development/reconstruction-gui-cc-2026-11-11.md)

| CC | 動かす値 | 試し方 |
| --- | --- | --- |
| 7 | Slotの音量 | 100→0。該当パートのレベルが下がる |
| 10 | Slotのパン | 0で左、64で中央、127で右。別のパートを対照にする |
| 11 | Expression | 127→40→127。長い音の強弱を変える |
| 64 | サステイン | 127で押下、0で解除。保持音を使う例でReleaseを確認する |
| 1 | モジュレーション | 効果が設定されたProgramで試す |
| PBend | ピッチベンド | CC番号の代わりにPBendを選び、効果の深さをProgramと曲の両方で確認する |

7・10・11はHALion 7のポートAとBで別パートと比較しています。残響中は、元の音量を下げても共有AUXの尾を聞けることがあります。モジュレーション、ピッチベンド、サステインの音の変わり方はProgramの設定にもよります。[HALion 7の比較WAV](../../development/halion-mixer-2026-12-07.md) · [HALionの工場MIDI割り当て](https://www.steinberg.help/r/halion/7.5/en/halion/topics/midi_editing_and_controllers/midi_controller_assignment_automation_and_factory_c.html)

## HALionのMixerで調整する

エディターのMixerを開き、Slotのフェーダーとパンを手で調整できます。この状態をProjectやMultiに保存できます。次の再生でBandやSequenceが同じ項目へ値を送ると、演奏データの値が適用されます。曲として再現したいフェードやパンはSequenceに記録し、HALion側のバスや共有エフェクトはMixerに作ってから保存します。[保存・移行・書き出し](save-export.md)
