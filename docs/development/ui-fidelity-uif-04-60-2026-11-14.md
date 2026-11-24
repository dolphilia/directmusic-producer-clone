# UIF-04-60 Output StatusのPChannel名編集

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `meter-45-edit-pchannel-name.jpg` | 385×96 pxのEdit PChannel Name。11:の右の入力欄でOcarinaが全選択。右側にOKとCancel。 |
| `meter-46-name-edit-preview.jpg` | 入力欄でBirdを編集中。 |
| `meter-48-name-reopen.jpg` | Cancel後に開き直すとOcarinaが全選択。 |
| `meter-50-name-committed.jpg` | 1280×752 px。BGNightの表示中にOKで確定し、Output Statusが11 Birdに更新。 |
| `meter-52-name-visible-in-strip.jpg` | SSBirdへ切り替えても11 Birdを保持。TimelineのPattern行は11 (Bird)。 |
| `meter-55-name-restored.jpg` | Ocarinaへ戻すと、Output StatusとSSBirdのPattern行の両方に反映。 |

[原版の実機記録](../../legacy/windows/docs/analysis/original-gui/ui-13-synth-output-status.md#チャンネル名の変更) · [原版の編集ダイアログ](../../legacy/windows/docs/analysis/original-gui/figures/meter-45-edit-pchannel-name.jpg) · [原版のPattern行](../../legacy/windows/docs/analysis/original-gui/figures/meter-52-name-visible-in-strip.jpg)

L。macOS 15.6.1、Retina 2×のRelease、1280×828 ptと900×828 pt。合成のBirdには1/4の6小節、PChannel 11の内蔵PatternとDLSを用意し、別のNightエディターから改名した。Ocarinaは試験用のMac設定で指定した。変更前は汎用のPChannel Nameダイアログで、初期フォーカスはOK。名前を確定してもOutput Status内だけに反映していた。[合成素材の生成元](../../local/evidence/ui-fidelity/UIF-04-60/fixture.cpp) · [変更前のダイアログ](../../local/evidence/ui-fidelity/UIF-04-60/before-dialog.jpg)

変更後はネイティブタイトルのEdit PChannel Name。内容幅385 pt、高さ66 pt。11:と入力欄を横に置き、右に88×21 ptのOKとCancelを縦に配置した。最初に名前へフォーカスして全選択する。Macの設定にある名前を同じPChannel番号で照会し、開いているTimelineのSequence Partと、単一PChannelを参照するPattern Trackの行へ反映する。改名ではTimelineの選択やレイアウトを作り直さない。複数PChannelを参照するPattern Trackは共通のPattern見出しを使う。[変更後のダイアログ](../../local/evidence/ui-fidelity/UIF-04-60/main-dialog.jpg) · [実際のPattern行](../../local/evidence/ui-fidelity/UIF-04-60/macos-pattern-strip.png)

| 操作 | Macでの照合 |
| --- | --- |
| 11を右クリック、Birdを入力、取消し | 両幅で既存のOcarinaが全選択。通常幅はCancel、900 ptはEscapeで閉じ、11 Ocarinaを保持。開き直してOcarinaの全選択を確認。 |
| Birdを確定し、別のSegmentへ | 通常幅はOK、900 ptはReturnで確定。Night表示中のボタンが11 Birdに変わり、Birdへ切り替えると内蔵Pattern行に11 (Bird)を表示。 |
| 別起動と元の名前への復元 | 通常幅の保存済み設定を別プロセスで読み、Birdを開いた時点でPattern行に11 (Bird)。再生するとOutput Statusにも11 Birdが出た。別起動はReturn、900 ptはOKでOcarinaへ戻し、両方の表示が更新された。 |

保存先は既存のMac設定ファイル。原版でチャンネル名がどの範囲に保存されるかは、この記録からは確定できない。PRO、SGP 2本、DLPは全バイト一致し、Core Audio診断では各プロセスでPChannel 11の同じ内蔵Patternを48 kHzで再生してDLS 53,280 framesを確認。Release CTest 145件成功。音響録音・聴取と物理MIDIは今回未検証。編集とPattern行への反映を修正して受入。[操作記録](../../local/evidence/ui-fidelity/UIF-04-60/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-60/verification.txt) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-60/ctest-release.log)
