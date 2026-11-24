# UIF-04-71 Audio Initialization Settingsの音源候補とOther

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `opt-81-synth-list.jpg`（249×50 px） | 既定のNot Specified (Use DirectMusic Default)の下にMicrosoft GS Wavetable Synth、Microsoft MIDI Mapper、Microsoft Synthesizer。前者2つにはエミュレート済みの表記。 |
| `opt-82-gs-synth-preview.jpg`（566×350 px） | GS Wavetable Synthの仮選択。Number of Voices 64、Sample Rate 22 kHz、Adjust Latency 55 msは引き続き操作できる表示。 |
| `opt-88-midi-options-reopen.jpg`（566×350 px） | Cancel後の再表示で既定の音源、22 kHz／22050 Hz、Echoオフ、1–16に復元。 |
| `opt-90-other-rate-entered.jpg`（566×350 px） | Otherを選び、その直下のHz欄に32000を入力。原版での確定と再生は未観測。 |

[原版の調査本文](../../legacy/windows/docs/analysis/original-gui/ui-13-transport-options-live.md#audio-initialization-settings) · [原版4枚](../../local/evidence/ui-fidelity/UIF-04-71/original.jpg)

変更前のMac版では音源が読み取り専用の1行で、22 kHzを選んでもHz欄には開いた時点の48000が残った。Default Synthesizerを原版と同じクラシックコンボに変更し、Macで実際に使用するProducer PCM and built-in tonesを既定とした。Windows固有の3候補は名前とWindows onlyを表示し、選択を無効にした。Core Audio Outputは実際の出力機器を別欄に表示する。初期レートはMacのDevice Defaultを使用し、検証機では48000 Hz。原版の22 kHzに対応する数値は、Macで22 kHzを選ぶと22050 Hzと表示される。[変更前の22 kHz](../../local/evidence/ui-fidelity/UIF-04-71/before-22k.jpg) · [Macの音源候補](../../local/evidence/ui-fidelity/UIF-04-71/synth-list-detail.png) · [Core Audioの機器候補](../../local/evidence/ui-fidelity/UIF-04-71/narrow-core-audio-list.jpg) · [設定画面](../../apps/desktop/src/appearance/TransportOptions.cpp) · [実出力機器の列挙と設定](../../modules/engine/src/audio_player.cpp)

| macOS 15.6.1のRelease | 確認結果 |
| --- | --- |
| 1280×828 pt | 4候補を表示。下キーとReturnでWindows候補へ移らず、既定音源を表示したままNumber of Voices、Sample Rate、MIDI output offsetの欄が有効だった。22 kHzでは22050を灰色で表示し、Otherでは数値キーで32000を入力できた。Cancel後は既定音源、Device Default、Echoオフ、1–16に戻った。 |
| 900×828 pt | Otherの32000を入力し、22 kHzの読み取り専用表示を経てOtherへ戻すと、編集中の32000を保持した。Escで取り消して再表示すると、Device Defaultと実際の48000 Hzを表示した。 |
| 32000 Hzと48000 Hzの確定 | MacBook Proのスピーカーを選んで32000 Hzを適用すると、出力機器が受け付けない旨を表示した。再表示でSystem Default／Device Defaultに戻り、callbackは48000 Hzで継続した。同じスピーカーと対応する48000 Hzは保存され、別起動で機器と48 kHzを復元した。固定Sequenceの再生を48 kHzのCore Audio callbackで確認した。 |

4枚を照合し、コンボ表示、Hz欄の連動、Otherの編集とCancelを修正して受入。Windows固有の3音源の仮選択と発音は保留として記録した。GM SetとCustom DLS SetsのDownload／Unloadは、Macではロード済みPCMの表示との違いが残る。素材2本のSHA-256は一致し、Release CTest 145件が成功した。実音の録音・聴取は未検証。[22 kHzの表示](../../local/evidence/ui-fidelity/UIF-04-71/final-wide-22k.jpg) · [900 ptでOtherに戻した値](../../local/evidence/ui-fidelity/UIF-04-71/narrow-other-restored.jpg) · [32000 Hz確定時の表示](../../local/evidence/ui-fidelity/UIF-04-71/narrow-unsupported.jpg) · [別起動の設定](../../local/evidence/ui-fidelity/UIF-04-71/reopened-options.jpg) · [操作記録](../../local/evidence/ui-fidelity/UIF-04-71/ax.json) · [独立検査](../../local/evidence/ui-fidelity/UIF-04-71/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-71/ctest-release.log)
