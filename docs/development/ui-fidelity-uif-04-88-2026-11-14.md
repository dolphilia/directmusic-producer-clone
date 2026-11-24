# UIF-04-88 WaveエディターのSnap To Zeroと再起動

| 原版画像（O） | 目視した状態 |
| --- | --- |
| `waverestart-25-snap-initial-menu.jpg` | SfxCowの波形面の右クリック。最上段のSnap To Zeroにチェックがあり、波形の背景は白。 |
| `waverestart-27-snap-off-menu.jpg` | 同じメニューでSnap To Zeroのチェックが外れる。Zoom 1:64。 |
| `waverestart-29-snap-off-selection.jpg` | ドラッグ範囲だけが赤。選択は22,016〜33,024サンプル（両端を含む）。 |
| `waverestart-40-snap-after-restart-menu.jpg` | 別起動して同じWaveを開くと赤い範囲が消え、Snap To Zeroにチェックが戻る。 |
| `waverestart-42-snap-on-selection.jpg` | 同じドラッグで22,008〜33,010サンプルを選択。原版調査では両端の前後でPCMの符号が反転。 |

原版のSfxCowは44.1 kHz・16-bitモノラル・63,868サンプル。入力ファイルは手元の作業ツリーに見つからなかったため、原版のサンプル値は調査記録から採った。[原版調査](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-tempo-restart.md#snap-to-zero-をオフにして再起動) · [原版5枚](../../local/evidence/ui-fidelity/UIF-04-88/original.jpg) · [原版のサンプル表示](../../local/evidence/ui-fidelity/UIF-04-88/original-status.jpg)

## 修正とMacでの照合

変更前のWaveエディターは開いた直後に全域を青く表示していた。波形を白地に黒で描き、明示した選択範囲を赤く表示するようにした。初期状態でもAuditionやExport PCMで全域を扱えるよう、内部の既定範囲は保持する。波形の右クリックメニューは本体ウィンドウ内の押下位置に出し、項目名をSnap To Zeroに合わせた。起動時にオンを既定とする処理とPCMの吸着処理は既存実装を使用した。[選択表示の比較](../../local/evidence/ui-fidelity/UIF-04-88/selection-comparison.jpg) · [Waveエディターの処理](../../apps/desktop/src/editors/WaveEditor.cpp)

L。macOS 15.6.1、Retina 2×、Release。試験用ProjectのSfxAlarm Studyは48 kHz・16-bitモノラル、440 Hzの合成波、96,000フレーム。1280×828 ptと900×828 ptでPCM Editを開き、両起動とも同じ表示範囲0〜96,000フレームを使った。右クリックで初期のチェックを確認してオフにし、両幅でドラッグした。Waveを保存せず、Projectを開いたまま通常終了した。[試験素材の生成元](../../local/evidence/ui-fidelity/UIF-04-88/fixture.cpp) · [初期のチェック](../../local/evidence/ui-fidelity/UIF-04-88/main-initial-menu.jpg) · [オフのメニュー](../../local/evidence/ui-fidelity/UIF-04-88/main-off-menu.jpg)

別プロセスで同じProjectのWaveを開くと、選択色は消え、PCM Editの範囲は0〜96,000に戻った。右クリックとLoop ToolsでSnap To Zeroがオンであることを確認した。各幅で再起動前と同じ座標をドラッグし、保存されたPCMを独立に読み出して、両端が最寄りのゼロ交差に移ったことを確認した。Macの終了欄は範囲に含めない境界を示す。[別起動の無選択状態](../../local/evidence/ui-fidelity/UIF-04-88/restart-unselected.jpg) · [別起動の右クリック](../../local/evidence/ui-fidelity/UIF-04-88/restart-on-menu.jpg) · [PCMと操作の照合](../../local/evidence/ui-fidelity/UIF-04-88/verification.json)

| 幅 | オフ時の開始／終了境界 | 別起動後オンの開始／終了境界 | オン時の境界直前→直後のPCM |
| --- | ---: | ---: | --- |
| 1280 pt | 24,436／36,267 | 24,437／36,273 | −137→240、274→−103 |
| 900 pt | 25,137／36,190 | 25,146／36,164 | 172→−206、240→−137 |

選択表示とメニューの表示位置を修正して受入。Macの波形面はPCM Editの数値欄とボタンを併設し、原版とは配置とメニューの見た目に差が残る。試験素材6ファイルのSHA-256は一致し、Release CTest 145件、core ASan／UBSan 144件が成功した。音響録音・聴取は未実施。[操作記録](../../local/evidence/ui-fidelity/UIF-04-88/ax.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-04-88/ctest-release.log) · [core ASan／UBSan](../../local/evidence/ui-fidelity/UIF-04-88/ctest-core-asan.log)
