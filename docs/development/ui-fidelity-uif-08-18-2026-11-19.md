# UIF-08-18　StylePlayerの素材なし入口と復帰

macOS Releaseの1280／900 ptで、StyleがないProjectからの案内と編集への復帰を修正して受け入れた。案内は、独立した原版EXEの素材なし起動に対するMacの根拠付きの近似とした。同じプロセスでStyleのあるProjectに切り替え、同じ入口から試聴できることも確認した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-18/verification.json)

## 原版資料と比較条件

O。素材を置いていない別ディレクトリで原版の同じEXEを起動した観測では、操作ツールに窓が現れず、メインウィンドウハンドルは0で、プロセスが残った。該当するApplication Errorイベントは確認されず、調査者はパスとPIDが一致する試験プロセスを終了した。この試行は本文で照合した。本文のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。素材なし試行の掲載図はなく、StylePlayer文書の54/54点は前ケースまでに目視済み。[原版の素材なし起動](../../legacy/windows/docs/analysis/original-gui/ui-14-styleplayer-live.md#about移動終了素材なしの起動)

L・D。前ケースの比較素材から2つのProjectを用意した。両方が同一の `Embedded.sgp`、`Chordmap1.cdp`、`Harmony PCM.dlp` を持つ。Segmentには内蔵Pattern Trackがあり、外部Style Trackはない。Styleあり側のProjectには `Relative Style.stp` のファイルとProject索引を加えた。幅ごとにコピーし、macOS 15.6.1のRetina 2×で本体が2560×1656／1800×1656 pxになるようにした。[比較用Projectの準備](../../local/evidence/ui-fidelity/UIF-08-18/setup.py)

## 案内と編集への復帰

I・L。基準版はProjectにStyleがない間、`Add-Ins > StylePlayer...` を無効にしていた。メニューから選べるようにし、既存の `Open a Style in this Project first` を本体に関連付けて表示した。MIDI録音中は項目を無効にする既存条件を維持した。[メニューの条件](../../apps/desktop/src/Main.cpp#L2288) · [StylePlayerの入口](../../apps/desktop/src/Main.cpp#L7835)

L。両幅でProject Treeから `Embedded.sgp` を開き、停止中のカーソルを `4:1:192`（9408 tick）に置いた。Add-InsからStylePlayerを選ぶと案内が開き、OKのクリックと再表示後のEscapeで閉じられた。どちらも同じSegment、Primaryの選択、カーソル、横スクロール0を保持した。案内の前後でCore Audioのcallbackは進み、Primary・Secondary・試聴の起動とDLS発音は0件だった。閉じた後にルーラーを操作し、カーソルが12448 tickへ移ることを確認した。[1280 ptの案内](../../local/evidence/ui-fidelity/UIF-08-18/wide-warning.txt) · [900 ptの案内](../../local/evidence/ui-fidelity/UIF-08-18/narrow-warning.jpg) · [900 ptのEscape後](../../local/evidence/ui-fidelity/UIF-08-18/narrow-escape-restored.jpg)

L。各プロセス内でStyleあり側のProjectに切り替え、`Embedded` を開いて同じAdd-Ins項目を選んだ。`Relative Style`、Song、12小節、Intro／Endオンで停止状態から始まり、Play Previewで48 kHz／256フレームのCore Audio callbackにDLSの出力が現れた。Cancelで試聴を停止し、`Embedded` に復帰した。Styleなし側を再び開くと、カーソル12448 tickと停止状態が復元された。両幅で通常終了後にStyleなし側4ファイルとStyleあり側5ファイルのSHA-256・更新時刻が一致した。Debug／Releaseの構成・ビルド・CTest各147件が成功した。[900 ptのStylePlayer初期値](../../local/evidence/ui-fidelity/UIF-08-18/narrow-with-initial.txt) · [照合コード](../../local/evidence/ui-fidelity/UIF-08-18/verify.py) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-18/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-18/ctest-release.log)

## 残差と次のケース

原版で窓が現れなかった原因と、素材なし試行の採取JSON・画面の直接照合は保留。Macの録音中のメニューはコードで確認した。発音の確認範囲はCore Audio callbackまで。900 ptの予備試行でネイティブのOpenパネルからSegmentを直接開いた後、操作ツールでルーラーの入力を確認できなかったため、受入試行では両幅でProject Treeから開いた。次はFarm Demoの素材あり初期画面。[予備試行の記録](../../local/evidence/ui-fidelity/UIF-08-18/narrow-file-picker-trial/narrow-full-cursor-check.txt) · [計画書](../plans/macos-original-gui-refinement-plan.md)
