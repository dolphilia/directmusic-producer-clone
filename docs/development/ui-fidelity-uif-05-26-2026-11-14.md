# UIF-05-26 試験DLPの再読込後にRegion表示と演奏を照合する

## 原版の観測

O。DirectMusic Producer 5.3.0.900のRegion Propertiesを、鍵盤上のRegion矩形とProject Treeで開いた画像を各1枚目視した。両方でC6〜D#9のOcarina Regionを表示し、Sample/PlaybackのOverride Wave Settingsはオフ。LoopとForwardは灰色で選択され、Sample Length 81,438、Start 29,198、Length 23,176が見える。調査本文によると、再読込直後のDLPはRegionのループ種別1、Waveの既定値0で、先に収録した演奏は長い2音でループ後の1,134 Hzを検出した。鍵盤上の入口の画像はUIF-05-17で目視済み。Treeの画像を台帳に加えた。[原版の再読込と録音](../../legacy/windows/docs/analysis/original-gui/seg-14-dls-note-release.md#読み直した-region-の表示と録音) · [鍵盤側のProperties](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-62-region-rectangle-properties.jpg) · [Tree側のProperties](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-65-probe-release-tree-props.jpg)

## 保存値、再読込直後の演奏と表示

L。UIF-05-25の44,601 HzのLoop and Release作業コピーを使い、3種類のDLPをそれぞれ新しいReleaseプロセスで開いた。各回でRegion Propertiesを開く前に、Segment1の3ノートをPlay From Startから自然終了まで収録した。RegionとWaveの `wsmp` はそれぞれ種別1と0で、両方にStart 29,198・Length 23,176を保存していた。Region Rootは85（C#7）、Wave Rootは60（C5）。PCM・Articulation・SGP・PROは共通とし、試験前後で各入力のハッシュが一致した。[試験コピーの生成](../../local/evidence/ui-fidelity/UIF-05-26/prepare.py) · [独立照合](../../local/evidence/ui-fidelity/UIF-05-26/verification.json)

| DLP | 親窓 | 再読込後のSample/Playback | 先頭からの演奏 |
| --- | --- | --- | --- |
| Macで保存したコピー | 1280 pt | UIF-05-19でOverrideオンとLoop and Releaseを確認済み | Loop and Release |
| Macの表示用記録 `prlp` を除いたコピー | 1280 pt | 両入口でOverrideオン、Loop and Release。開始と長さを編集可能 | Loop and Release |
| `prlp` の表示用フラグだけをオフにした対照 | 900 pt | 両入口でOverrideオフ、灰色のForward。開始と長さも灰色 | Loop and Release |

L。1280／900 ptの浮動Propertiesは782×464 px。矩形の右クリックメニューのProperties、TreeのC6〜D#9行のF11が同じタイトルとSample/Playbackを表示した。どのDLPの演奏も10.000秒、15,360 ticksで自然終了し、Offsetが0.000秒に戻った。48 kHz・16-bitステレオ収録の無音を除いた480,000フレームは、前回のLoop and Releaseの範囲書き出しと全バイト一致した。前回と同じ測定倍率を適用した結果、1,134 Hzは短い音で閾値未満、長い2音は1.690／2.215秒で検出した。原版の元録音、元のDLP、音響録音・聴取は未確認。[記録なしの右クリック](../../local/evidence/ui-fidelity/UIF-05-26/unmarked-context.jpg) · [記録なしのTreeからF11](../../local/evidence/ui-fidelity/UIF-05-26/unmarked-tree.jpg) · [対照の右クリック](../../local/evidence/ui-fidelity/UIF-05-26/off-context.jpg) · [対照のTreeからF11](../../local/evidence/ui-fidelity/UIF-05-26/off-tree.jpg) · [対照の演奏WAV](../../local/evidence/ui-fidelity/UIF-05-26/outputs/off.wav)

I。現行Macでは `prlp` の記録がない場合、RegionとWaveのPlayback値が異なるとOverrideをオンにしてRegionの値を見せる。演奏側はRegionの `wsmp` を使う。原版と同じ表示・発音の組み合わせは対照で確認できたが、原版の実ファイルでどの条件が表示をオフにしたかは特定できなかった。記録のないDLPすべてに適用すると、既存のDLPの有効なRegion設定も灰色になる。通常の再読込時の表示差は保留にし、製品コードの変更は今回見送った。両入口、保存値および再読込直後の発音は受入。[表示の判定](../../apps/desktop/src/editors/ProducerProperties.cpp#L2782) · [演奏に使うRegion値](../../apps/desktop/src/playback/DlsPlayback.cpp#L14)

L。初回の明示設定コピーではメニューのキー操作でInsert Regionが実行され、Command-Zでは戻らなかった。未保存で破棄し、後続の2試行ではメニューのPropertiesを直接選択した。記録なしコピーは演奏収録とProperties確認の後、終了処理付近で一度SIGSEGVになった。macOSの描画スタックに異常が記録された。新しいプロセスで両入口・無変更保存から終了を再試行し、DLPに変更がないことと終了コード0を確認した。原因は未特定。Release CTest 145件成功。次は対照で灰色のForwardからOverrideを入れ直し、保存前の発音を照合する。[操作記録](../../local/evidence/ui-fidelity/UIF-05-26/ax.json) · [初回クラッシュの抜粋](../../local/evidence/ui-fidelity/UIF-05-26/unmarked-exit-crash.json) · [再試行の終了コード](../../local/evidence/ui-fidelity/UIF-05-26/unmarked-retry.exit) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-26/ctest-release.log)
