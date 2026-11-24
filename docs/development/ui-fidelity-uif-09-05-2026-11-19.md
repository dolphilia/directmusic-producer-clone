# UIF-09-05　S4のStylePlayer・和声・Motif

UIF-09-05を受け入れた。固定した展開済みarm64 Releaseで、900×580 ptのStylePlayer、Seedの取消しと確定、保存・別起動・同一設定の再生成を照合した。accordionを個別停止した後もPrimaryは24秒まで続いた。内蔵Patternと外部Styleの範囲WAVは両方ともR7とバイト一致。Release CTestは147件成功した。[独立照合結果](../../local/evidence/ui-fidelity/UIF-09-05/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-09-05/ctest-release.log)

## 原版と比較入力

O。原版StylePlayerの図02はStyle・ChordMap・Band・生成と試聴を一つに収めた独立窓。図05ではChordMapの候補、図07ではRock IのBand 9件を確認した。UI04の図08ではaccordionのPerformance BoundaryがBeat、TimingがQuick Response。本文と4図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。今回のMacは合成Projectの設定を使い、モーダルの生成欄、Seed、演奏と試聴の入口はMacの実装に従った。[StylePlayerの図02](../../legacy/windows/docs/analysis/original-gui/figures/sp-02-visible.jpg) · [ChordMapの図05](../../legacy/windows/docs/analysis/original-gui/figures/sp-05-chordmap-list.jpg) · [Bandの図07](../../legacy/windows/docs/analysis/original-gui/figures/sp-07-band-list.jpg) · [accordionの境界](../../legacy/windows/docs/analysis/original-gui/figures/style-archive-08-boundary-tab.jpg) · [資料のSHA-256](../../local/evidence/ui-fidelity/UIF-09-05/original.sha256)

L。展開済みR7で使用した `S4 Integration.pro` と6子文書を作業用に複製した。範囲WAVではR7の内蔵／外部用Projectも別に複製した。再生と範囲出力は比較用にStandard Stereoを指定した。[作業用7ファイル](../../local/evidence/ui-fidelity/UIF-09-05/input-before.sha256) · [範囲用入力の検査](../../local/evidence/ui-fidelity/UIF-09-05/range-input.sha256)

## StylePlayerの取消し・確定・再生成

Relative Style Arrangementを開いて本体を900×580 ptに縮め、Add-InsからStylePlayerを呼び出した。ダイアログは570×571 ptで、下段のRecompose、Recompose & Play、Cancel、StylePlayer Menuまで表示された。StyleはRelative Style、ChordMapはChordmap1、Bandの表示はHarmony Signal、テンプレートはExternal。Rising、12小節、Variation 2、Seed 321、IntroとEndはオフ。Seed 483を入力してEscで閉じると、次に開いた欄には321が出た。取消しの前後で再生開始と非ゼロ出力はいずれも0だった。[900×580 ptのダイアログ](../../local/evidence/ui-fidelity/UIF-09-05/narrow-styleplayer-initial.jpg) · [483の仮入力](../../local/evidence/ui-fidelity/UIF-09-05/cancel-seed-483.jpg) · [取消し後の再表示](../../local/evidence/ui-fidelity/UIF-09-05/cancel-seed-restored.jpg)

Seed 322を入力してRecomposeとSave Fileを行った。R7のSeed 322保存物と全バイト一致し、この素材ではSeed 321保存物との差はSeed欄の1バイトだった。Undoと保存で321に戻し、別プロセスで同じレシピを復元してRecomposeした。両方の保存SGPは元と全バイト一致した。RIFFでStyle・ChordMap・ExternalのGUID、規則版1、PChannel 1のVariation 2を12小節分確認した。生成音符は各小節の第4拍に1音、長さ192 tickで、第1小節がMIDI 65（F）、以降が67（G）。6子文書は入力とバイト一致し、PROにはArrangement参照のFILETIMEだけが記録された。[Seed 322の保存](../../local/evidence/ui-fidelity/UIF-09-05/seed-322.sgp) · [別起動のレシピ](../../local/evidence/ui-fidelity/UIF-09-05/reopen-styleplayer.jpg) · [再生成後の保存SGP](../../local/evidence/ui-fidelity/UIF-09-05/seed-321-recomposed.sgp) · [保存後のSHA-256](../../local/evidence/ui-fidelity/UIF-09-05/input-saved.sha256)

初回終了直後のGUI観測で診断引数なしのプロセスが立ち上がったため、編集せず終了した。ここで採用した別起動の画面と再演奏は、専用設定・診断引数を持つPIDを照合し直して採取した。[初回プロセス](../../local/evidence/ui-fidelity/UIF-09-05/edit-process.txt) · [検証した別起動プロセス](../../local/evidence/ui-fidelity/UIF-09-05/replay-process.txt) · [Project復元直後](../../local/evidence/ui-fidelity/UIF-09-05/reopen-project-verified.jpg)

## 保存済み境界での重ね再生

本体を900×828 ptに戻し、Treeからaccordionを開いてPartを展開した。保存済みMotifは開始192、ループ384〜1,536 tick、反復6回、境界Beat。PrimaryをRelative Style Arrangementに設定し、先頭から演奏中にMotifエディターのSaved Boundaryで重ねた。WAVの右chはPrimary開始から72,000 frames（1.500秒）のBeatで始まり、各3,000 framesの8音が出た。R7の開始は48,000 frames（1.000秒）で、各開始位置にそろえた右chの117,000 framesはバイト一致した。[Saved BoundaryとPrimary](../../local/evidence/ui-fidelity/UIF-09-05/motif-capture-armed.jpg) · [重ね再生の画面](../../local/evidence/ui-fidelity/UIF-09-05/motif-layered.jpg) · [演奏WAV](../../local/evidence/ui-fidelity/UIF-09-05/output/S4%20Layered.wav)

Motif側のStop後も、Core Audio診断でPrimaryの時刻が進み、非ゼロ出力が5,824 frames増えた。Primaryは36,864 tick・24.000秒で自然終了し、停止後のpeakは0。48 kHz／256 framesの処理はDLS 96,000 frames、そのうちMotifが24,000。左chの12音と24秒の1,152,000 framesは、開始位置をそろえたR7とバイト一致した。出力・収録のドロップは0件。[Motif停止直後](../../local/evidence/ui-fidelity/UIF-09-05/motif-stopped-primary-running.json) · [Primary継続](../../local/evidence/ui-fidelity/UIF-09-05/primary-after-motif-stop.json) · [自然終了](../../local/evidence/ui-fidelity/UIF-09-05/primary-ended.json)

Embedded／Externalをそれぞれ先頭に置いたR7のProjectコピーを別プロセスで開き、0〜6,144 tickを48 kHz・16-bitステレオで書き出した。各192,000 framesの範囲WAVはR7の対応ファイルと全バイト一致した。原版ファイルとの生成結果の直接比較、音響録音・聴取、物理MIDIは未検証。[内蔵PatternのWAV](../../local/evidence/ui-fidelity/UIF-09-05/output/s4-embedded.wav) · [外部StyleのWAV](../../local/evidence/ui-fidelity/UIF-09-05/output/s4-external.wav) · [照合コード](../../local/evidence/ui-fidelity/UIF-09-05/verify.py)

次は同じ候補でUIF-09-06のS5を照合する。[計画書](../plans/macos-original-gui-refinement-plan.md#uif-09-統合と引継ぎのケース)
