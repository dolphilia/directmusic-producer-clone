# UIF-05-30 Projectを閉じるときのDLPの保存確認とView

## 原版の観測

O。`dlsrelease-76-close-probe-release.jpg` は、子窓のWaveとTreeを表示したまま、Close Projectで `The DLS Collection 'FarmGame.dlp' has been modified. Save changes?` と警告を出す。ボタンの順はYes、Yes All、No、No All、Cancel。本文ではNoを選んだ。`dlsrelease-79-final-view.jpg` では子窓とTreeの行が消え、灰色の作業領域、空のStatus Bar、x100%が残る。ViewでチェックされているのはProject Tree、Standard Toolbar、Status Bar、Transport Controlsの4項目。青い光と黒い矢印は操作ツールの表示。[保存確認](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-76-close-probe-release.jpg) · [閉鎖後のView](../../legacy/windows/docs/analysis/original-gui/figures/dlsrelease-79-final-view.jpg)

## 修正と照合

L。UIF-05-29の未変更の比較素材から2組の試験用コピーを作成した。各幅でInstrumentのEditからOcarinaを開き、F11でLoop Endを52,373から52,374に増やした。F11を閉じてFileのClose Projectを実行すると、既存の5ボタンの確認がDLPを名指しし、Yesにフォーカスが入った。1280 ptではEscでWaveに戻り、52,374が残ることを確認してから再度開いてNoをクリックした。900 ptではTabを2回押してNoへ移動し、Enterで破棄した。[1280 ptの保存確認](../../local/evidence/ui-fidelity/UIF-05-30/main-prompt.jpg) · [Esc後に保持した数値](../../local/evidence/ui-fidelity/UIF-05-30/main-cancel-retained.jpg) · [900 ptでNoにフォーカス](../../local/evidence/ui-fidelity/UIF-05-30/narrow-no-focused.jpg)

L。閉鎖直後は `No primary` とElapsed／Offsetのゼロを表示していた。閉鎖中はこれらの欄を隠してStatus Barを空にし、操作のヒントに使える領域を保った。1280／900 ptともTreeに行がなく、子窓も消え、PrimaryとCurrent Tempoが空欄で、Play From Startが無効、x100%とViewの標準4項目が残った。MacにはView末尾のZoom In／Zoom Out／Transport、Transport行のBeat・Bar・Panicが残る。確認中に原版が表示する `Saving Project...` と、Wave表示中のTransport対象名にも差がある。[Status Barの実装](../../apps/desktop/src/Main.cpp#L1786) · [修正前](../../local/evidence/ui-fidelity/UIF-05-30/main-status-before.jpg) · [修正後](../../local/evidence/ui-fidelity/UIF-05-30/main-status-after.jpg) · [900 ptのView](../../local/evidence/ui-fidelity/UIF-05-30/narrow-view.jpg)

L。両幅で保存物と複製元をSHA-256で再照合し、DLP・PRO・SGPは全バイト一致した。別起動時に空のTree、x100%、標準Viewの4項目を確認し、Fileから同じPROを開き直した。Segment1の停止表示が戻り、WaveはC5、Start 29,198、End 52,373、Length 23,176を復元した。今回は画面とファイルを照合した。[別起動直後](../../local/evidence/ui-fidelity/UIF-05-30/restart-empty.jpg) · [別起動後のWave](../../local/evidence/ui-fidelity/UIF-05-30/restart-wave.jpg) · [検証結果](../../local/evidence/ui-fidelity/UIF-05-30/verification.json)

閉鎖直後のStatus Barを修正して受入。Release CTest 145件成功。DLS RegionとNote Offの文書は37枚すべてを目視した。次はSfxCowの既存項目とWave文書の初期状態を照合する。[Release CTest](../../local/evidence/ui-fidelity/UIF-05-30/ctest-release.log)
