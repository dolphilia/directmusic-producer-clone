# UIF-06-64 Style TrackのSeed自動生成とEnableの入れ直し

## 原版の資料と比較条件

O。図20はGenerate New Seed直後で、Seed Variationsタブを開いたままボタンに点線のフォーカス枠が残り、確認ダイアログは出ない。図21は開き直したEdit Variation Seedで351406504全体を選択。図22はその値でMIDIを収録する第4小節で、Elapsedは3.615秒。図23はEnableを外し、フォーカスがEnableに残って2つのボタンが灰色になった状態。図24はEnableを入れ直して同じ値が全選択された状態。本文はEdit SeedをCancelで閉じても自動生成値を保存でき、生成値ごとの反復再生が一致したと記す。本文と5図のSHA-256を調査コミットと照合した。原版の生SGP・SMFは作業ツリーとGit履歴で見つからなかった。[原版本文](../../legacy/windows/docs/analysis/original-gui/seg-14-style-seed.md#手入力と自動生成) · [図20](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-20-generate.jpg) · [図21](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-21-generated-value.jpg) · [図22](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-22-generated-playing.jpg) · [図23](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-23-generated-disabled.jpg) · [図24](../../legacy/windows/docs/analysis/original-gui/figures/styleseed-24-generated-retained.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-06-64/reference.sha256)

L。UIF-06-63のSeed 777／Enable 1の合成Project2を幅ごとに複製した。両方ともSegment2の8小節、4/4、240 BPM、Repeat 0、外部Style1の1 PatternとPChannel 1の4 Variationを使用した。macOS 15.6.1のReleaseで子窓を最大化し、1280／900 pt（画像2560×1656／1800×1656 px）で比較した。900 ptではズームを1段下げ、両幅で8小節を表示した。原版画像は1280×752 px。[Seed 777の保存版](ui-fidelity-uif-06-63-2026-11-15.md#タブの修正と保存)

## 自動生成とフォーカス

L。修正前はGenerate New Seedをクリックすると値は更新されたが、フォーカスがSeed Variationsタブへ戻った。Enableを外す操作でもタブに戻った。Propertiesの更新中にSeed枠・チェックボックス・2ボタンを一度非表示にしていたため、このページで表示対象のままなら非表示を挟まないようにした。修正後は1280 ptでクリック、900 ptでTabからSpaceを使って生成。モーダルを出さずに同じタブが残り、ボタンの点線枠とアクセシビリティでフォーカスを確認した。Enableオフでも操作したチェックボックスにフォーカスが残り、2ボタンが無効になった。[修正箇所](../../apps/desktop/src/editors/ProducerProperties.cpp#L5062) · [修正前のクリック](../../local/evidence/ui-fidelity/UIF-06-64/wide-before-fix-mouse-focus.txt) · [1280 ptの生成直後](../../local/evidence/ui-fidelity/UIF-06-64/wide-generate.jpg) · [900 ptの無効化](../../local/evidence/ui-fidelity/UIF-06-64/narrow-disabled.jpg)

L。生成直後にEdit Seedを開き、1280 ptで1461606204、900 ptで4255037820の全選択を確認した。両方ともCancelで閉じて保存し、各幅で2回収録した。次にEnableオフを保存し、オンへ戻して同じ生成値を確認・保存し、3回目を収録した。各幅の3本は全バイト一致した。第4小節の収録中画像で赤いカーソル、240.00、収録ランプを照合した。Elapsed／Offsetは1280 ptで3.509秒、900 ptで3.669秒。[生成値の全選択](../../local/evidence/ui-fidelity/UIF-06-64/wide-generated-value.txt) · [900 ptの収録中](../../local/evidence/ui-fidelity/UIF-06-64/narrow-generated-1-midplay.jpg) · [Enableを戻した後の値](../../local/evidence/ui-fidelity/UIF-06-64/narrow-retained-value.jpg)

## MIDIと保存の照合

L。原版本文の351406504を両幅で入力・確定して収録した。8小節の音高は `84, 84, 84, 84, 72, 84, 48, 60` で原版本文と一致し、両幅のSMFも全バイト一致した。最後にSeed 1を再入力し、両幅のSMFとSGPがUIF-06-62のSeed 1に全バイト一致した。計10本のSMFでPPQN 768、250,000 µs／拍、4/4、PChannel 1の第1・第3拍のNote On 16件と各192 tickでのNote Off、48 kHzの監視で8.000秒・24,576 tickの自然終了と収録欠落0を確認した。[SMF・監視・保存の照合](../../local/evidence/ui-fidelity/UIF-06-64/verification.json)

L。両幅の各5保存版で、元のSGPとの差が `psrd` のSeedとEnableの2値に収まることを確認した。Enableオフは生成値／0、オンへ戻した保存版は生成値／1で、最初の生成値保存版と全バイト一致した。PROはすべてSegment2の更新時刻のみ変化し、外部Style1.stp、Chordmap1.cdp、Segment1.sgpは元と一致した。修正後のReleaseは再ビルドし、CTest 145件すべて成功した。[保存時のチェックポイント](../../local/evidence/ui-fidelity/UIF-06-64/verification.json) · [Releaseビルド](../../local/evidence/ui-fidelity/UIF-06-64/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-06-64/ctest-release.log)

## 判定と次のケース

図20〜24を目視（累計24／36）。生成ボタンとEnableのフォーカスを修正して受入。生成値のCancel後の保存、2回の試聴とEnableを入れ直した後の再生、原版記録の351406504、Seed 1への復元を照合した。原版の生成値の範囲・乱数源は未観測。生SGP・SMF、タイトルバー・収録行・Chord行の外観差、実音・物理MIDIは保留。次は図25〜27でSeed 1の保存版を別プロセスで開き、画面に戻る値と設定操作前の演奏を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-06-stylepattern和声の個別ケース) · [資料台帳](../plans/macos-original-gui-source-register.md)
