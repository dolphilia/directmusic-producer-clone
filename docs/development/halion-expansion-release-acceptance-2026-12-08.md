# HALion連携拡張のRelease受入

2026-12-08。Producer `82a4cac7`、JUCE 9.0.5、macOS 15.8.3 arm64、HALion 7／HALion Sonic 7 VST3 7.5.10.1206。外付け作業ディスクで通常のmacOS Releaseを構成・ビルドし、CTest 166件が通過した。生成されたアプリの作業コピーをアドホック署名し、実機検証に使用した。[拡張計画の統合受入](../plans/macos-halion-integration-expansion-plan.md#6-統合受入と公開判断) · [CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/ctest.log)

## HALion 7で新規Projectを作る

通常Releaseの画面から空のProjectを作り、MIDI/Performance Optionsの標準音源をGeneralUser GSからHALion 7に切り替えた。音符と空のBandを持つ4小節のSegmentを挿入した。曲頭のBandではブラウザーからPChannel 1に **[GM 001] Acoustic Grand Piano**、2に **[GM 002] Bright Acoustic Piano**、10に **[GM 129] Stereo GM Kit** を選んだ。3小節目のBandではPChannel 1に **All Bars**（Model C）を選んだ。[曲頭Bandの表示](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/halion/opening-selected-ax.txt) · [後半の音色検索](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/halion/organ-search-ax.txt)

段階2で確認したMultiを **Load Multi…** から読み込んだ。Producerの出力設定でMaster、Out 2、Out 3を有効にし、それぞれMain、Drums、Reverbと名付けた。ミキサーからPChannel 1と2のパンを12と115に設定して保存した。**オーディオを書き出し… → Mix and HALion buses** で0〜12,288 tickを書き出し、画面から4本のWAVを作れた。[出力設定の表示](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/halion/output-selected-ax.txt) · [書き出し設定の表示](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/halion/export-form-ax.txt)

最初の保存確認でCC7の値が12になっていたため、画面で100に修正した。PChannel 1のCC91を116にしてSegmentを保存し、パンとともにファイル内の値を照合した。同じProjectの複製では検証用処理で同じ値を設定し、CC91を0にした対照と、3小節目も曲頭のピアノを維持する対照を作った。GUIで保存したProjectを別起動で書き出すと、同じ値を設定した比較用Projectに対してBand切替前のPCMは最大1 LSB差、DrumsとReverbは全区間で一致した。Mainには切替後のオルガンで試行間の波形差が出た。[GUIから保存した値](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/halion/confirmed-gui/confirmed-gui-settings.txt) · [GUIで設定したProjectのWAV照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/gui-mixes-verified.json)

## HALion 7の別起動と信号の比較

48 kHz・16 bit・ステレオで、全区間384,000フレームと、5,376〜9,984 tickの範囲144,000フレームを書き出した。全区間・範囲とも、Main、Drums、Reverbを足した信号とミックスの最大差は1 LSBだった。範囲WAVと全区間の対応箇所の波形差はミックスで0.0084%、Mainで0.0121%。DrumsとReverbは対応サンプルが一致した。[PCMの検証結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/halion-verified.json)

| 照合した信号 | 比較結果 |
| --- | --- |
| 曲頭のGMピアノ2種のパン | PChannel 1は左1,214.8、右204.2 LSB RMS。PChannel 2は左392.1、右2,529.8 LSB RMS |
| 1音目の共有Reverbの残響 | 0.80〜1.08秒のOut 3はSend 116で363.6 LSB RMS、Send 0で0。同じ2回のMainとDrumsは全サンプル一致 |
| ドラムの分離 | 1.15〜1.22秒はOut 2が2,260.7 LSB RMS、Mainは無音 |
| 3小節目のオルガン | ピアノを維持した対照と、切替前のMainは最大1 LSB差。切替後4.29〜4.60秒の差分は1,465.6 LSB RMS |
| Core Audio callback | 曲頭から7.402秒まで、別起動では6,144 tickから6.667秒の位置まで収録した。両方で切替後の発音を確認 |

## HALion Sonic 7での新規Projectと追加出力

同じ4小節を別の新規Projectに挿入し、標準音源にHALion Sonic 7を選んだ。GM Multiを読み込み、`Factory GM` で音色名を登録した。曲頭はPChannel 1に **[GM 001] Acoustic Grand Piano**、2に単体Programの **Sonic Organ**、10に **[GM 129] Stereo GM Kit** を割り当てた。3小節目でPChannel 1を **[GM 017] Drawbar Organ** に替えた。HS MainとHS Out 2を選択してProjectを保存し、通常画面からミックスと2本の分割WAVを作った。曲頭のピアノはHS Out 2、ドラムと単体OrganはHS Mainへ入った。全区間と、別起動で作った範囲WAVのどちらも、バス合算とミックスの最大差は1 LSBだった。[SonicのBandと音色の表示](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/sonic/sonic-bands-ax.txt) · [出力と発音の照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/sonic-verified.json)

ミキサーからパン12と115、PChannel 1のSend 116を加えて保存した。別起動のWAVは、検証用処理で同じ値を設定した対照と全区間でサンプル単位で一致した。ピアノの左／右は1,967.8／330.7 LSB RMS、単体Organの左／右は371.6／2,385.9 LSB RMS。最初のピアノの残響はHS Mainで588.9 LSB RMS、Sendを0にした対照では0だった。[GUIから保存した値](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/sonic/confirmed-gui/confirmed-gui-settings.txt) · [GUIで設定したProjectのWAV照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/gui-mixes-verified.json)

追加出力が有効な状態では、Band切替後の最初のノート（4.29〜4.60秒）は、ピアノを維持した対照と差分0.087 LSB RMSだった。次のノート（6.05〜6.20秒）には2,849.5 LSB RMSの差があり、切替が遅れて反映された。Sonicの配線を保つため、Producerは追加バスを設定した場合に空きSlotへの先読みを抑止する。Projectの出力設定だけを外した対照では、切替後の最初の音が空きSlotからHS Mainに出て2,136.8 LSB RMSとなり、ピアノを維持した対照は同じ区間で無音だった。この対照では元のピアノが接続されたHS Out 2をモニターから外している。[先読みを選ぶ条件](../../apps/desktop/src/appearance/PluginInstruments.cpp#L247) · [追加出力を維持する設計](halion-expansion-sonic-band-switch-2026-12-08.md#sonic-7のband切替と空きslot)

分割出力とBandの位置を保ったまま、PChannel 1の切替後のノートだけを8秒遅らせた対照も作った。切替前のHS Out 2はピアノを維持した対照と全サンプル一致し、休符後の最初のノート（12.29〜12.60秒）の差分は2,655.0 LSB RMSだった。この構成では休符の間に同じSlotを準備でき、最初のノートからHS Out 2で切替先の音色が鳴った。[短い間隔と8秒の休符の比較](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/sonic-verified.json)

別起動のCore Audio callbackでは曲頭から7.381秒まで、6,144 tickから6.667秒の位置まで収録した。起動直後のPlayから初音までは曲頭で5.251秒、途中開始で10.990秒。途中開始で音源を準備して保存した試行は10.523秒、そのProjectを改めて開いてすぐ同じ位置から再生した試行は10.768秒だった。保存された準備情報には曲頭の **[GM 001]** が記録されており、途中開始で使った **[GM 017]** の準備結果は別起動で再利用されなかった。[途中再生の計測](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/sonic/seek.json) · [準備済みProgramの記録](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/sonic-prepared-metadata.json) · [保存後の計測](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/sonic/prepared/reopen.json)

## 既存Projectの回帰試験

以前のGeneralUser GS Projectを別起動から書き出し、48 kHz・336,000フレームのPCMが比較基準とサンプル単位で一致した。Core Audio callbackではSoundFontによる発音と、停止・再演奏後の発音を確認した。標準HALion 7、個別に割り当てたSonic 7 VST3、DLS、Waveが同時に鳴るProjectでは、96,000フレームのミックスが以前のReleaseと最大1 LSB差だった。[回帰試験の検証結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-acceptance.p9z2WKDc/regression-verified.json) · [混在Projectの比較基準](halion-expansion-baseline-and-automation-2026-12-08.md)

音源を1つずつ外した対照との差は、Wave 769、DLS 901、標準HALion 7 5,374、個別Sonic 7 4,786 LSBだった。差の最大値は比較基準と一致した。既存の名前付き奏法を使う両製品のProjectについては、同じ実装で書き出したWAVが変更前とバイト一致している。[奏法の回帰試験](halion-expansion-note-expression-2026-12-08.md#通常releaseでの再生とwav)

## 最新Releaseでの追試

後続のReleaseでは、Sonic 7の途中開始で準備したGM音色を保存・再利用できる条件を追加した。同じ位置での別起動はPlayから初音まで約10.0秒から約4.1秒になった。追加出力を設定したMultiについては、ステレオバスの列挙とSlot個別の出力の照会を試し、同じSlotで切り替える理由と8秒の休符での結果を追試した。[修正後の測定とVST3の照会](halion-expansion-sonic-prepared-split-2026-12-08.md)

同じReleaseで両方のGUI作成Projectを開き直し、分割WAVを書き出した。HALion 7のMainとミックスはBand切替前の192,000フレーム、DrumsとReverbは全384,000フレームが以前のReleaseと一致した。Sonic 7はミックスと分割2本の全384,000フレームが一致した。両方で分割の合計とミックスの最大差は1 LSB、6,144 tickからの再生はCore Audio callbackで発音を確認した。[最新Releaseでの比較結果](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-release-timing.CD9yLrPa/integration-verified.json)

同じReleaseの通常画面で、専用レーンの手描きカーブ、分割WAV書き出しの取消しと再試行、Sequenceから選んだ音色と各一覧の別起動時の復元を照合した。物理出力の聴取は2026-12-08に受入条件から廃止した。最終Releaseの全CTest 166件が通過した。[手描きカーブとWAV](halion-expansion-parameter-lanes-2026-12-08.md#最新releaseで専用レーンにカーブを描く) · [分割WAVの再試行](halion-expansion-output-buses-2026-12-08.md#最新releaseの画面で分割wavを取り消して再試行) · [Sequenceから選んだ音色の復元](halion-expansion-browser-collections-2026-12-08.md#通常releaseでsequenceから選び直す) · [最終CTestログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-lane-draw.pWLIK5iQ/ctest-release.log)

## 検証に使用したReleaseとProject

発音はCore Audio callbackとWAVで照合した。Sonic 7の追加出力を維持したBand切替は、8秒の休符を置いたProjectでも追試した。[検証済みRelease](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-prepared-start.u560edpF/DirectMusic Producer.app>) · [HALion 7のProject](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-release-timing.CD9yLrPa/halion/HALion 7 Release Acceptance.pro>) · [Sonic 7のProject](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-release-timing.CD9yLrPa/sonic/Sonic 7 Release Acceptance.pro>) · [Sonic 7の8秒休符のProject](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-prepared-start.u560edpF/regressions/stems/Sonic 7 Release Acceptance.pro>) · [検証時の音声機器](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/sonic-release-timing.CD9yLrPa/audio-hardware.txt)

アドホック署名のアプリを `open -a` から起動した試行は、外部ディスク上のProjectを開くファイルアクセスの許可待ちになった。macOSのログに `SystemPolicyRemovableVolumes` の許可要求があり、サンプルではProjectを開く `fopen` で止まっていた。Releaseの実行ファイルから同じコピーを開き直すと、HALion 7のSegmentと再生ボタンが表示された。[起動時のサンプル](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/halion-speaker-acceptance.xn10PDlW/launch.sample.txt) · [起動後の画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/halion-speaker-acceptance.xn10PDlW/launch-ax.txt)
