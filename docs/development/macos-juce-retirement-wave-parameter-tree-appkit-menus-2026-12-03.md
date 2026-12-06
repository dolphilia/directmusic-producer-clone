# Wave配置・ParameterとProject TreeのAppKitメニュー

横・縦Timelineで共用するWave配置とParameter行、ドック・浮動Project Treeのメニューを、AppKitの親子パネルと共用Reskia面へ接続した。既存の項目定義・コマンド・編集履歴を使い、標準経路のこれらのメニューの提示、入力、AXをAppKitが扱う。[Timeline](../../apps/desktop/src/editors/Timeline.cpp) · [Project Tree](../../apps/desktop/src/Main.cpp) · [メニュー接続](../../apps/desktop/src/appearance/ClassicContextMenu.h)

## Wave配置とParameter

署名済みarm64展開実行ファイルのSHA-256は `b3d73e530ec72d8b85f86514293726deb22ffd1beb3ef264d3d578249df65b00`、ZIPは `682e01e51d3ee210caa7d108a6dcf3340dfd7016e3ba4eb1c65c29695cfc7006`。標準160件と比較159件のCTest、外部保管先の一致と署名を確認した。[保管台帳](../../local/external-storage/juce-retirement-wave-param-appkit-context-menus-2026-12-03.tsv)

`Layer Study.pro` のWave行と `Param Proof.pro` のVelocity行で、日英のSnap Toの展開、GridとNone、Escで子と親を順に閉じる操作を確認した。英語2×で親のSnap To行の位置、幅、高さが先行と一致した。日本語1×では親子の初回描画失敗から復旧した。英語2×で配置のDeleteとDelete Parameter(s)、Undo／Redo、診断PNG、保存と別起動を照合した。保存SGPのSHA-256はWaveが `39bb411ec647d54d0b494730a917f4355ca4d9727f8b7de6ead59da1bb054000`、Parameterが `4c83f46f8f98cf458701e167f024d0b96398f09b6b42e51d855b5109ccd050ba` で、それぞれ先行と一致した。メニューの専用操作は横Timelineで行った。[WaveとParameterの実行資料](../../local/juce-retirement-dec01/appkit-wave-param-context-proof.6qeKnf/)

保存後のProjectを別プロセスで開いた。48 kHz Core Audioで、Waveは自然終了まで無音、Parameterは発音してStop後に無音へ戻った。両方のルーティング、外部callback、レンダー期限の欠落は0件だった。Projectから0〜6,144 tickを範囲書き出しし、Waveの192,000フレームとParameterの384,000フレームが先行候補のWAVに全バイト一致した。[実機と範囲書き出し](../../local/juce-retirement-dec01/appkit-wave-param-context-proof.6qeKnf/verified-project-ranges.txt)

## Project Tree

署名済みarm64展開実行ファイルのSHA-256は `66794b2a64163258f5723db618bcc37cb56297201e971eb0e9ff0254101d6ab6`、ZIPは `9d2d02438dd8ac31f3fdcf0952073c8eed84d8208279a97ff14bd331b96bd4b5`。標準160件と比較159件のCTest、外部保管先の一致と署名を確認した。この候補で、シートを開いた後に編集対象のリビジョンが変わった場合に、AudioPath・GUID・Variation Seedへの適用を抑止するようにした。[保管台帳](../../local/external-storage/juce-retirement-project-tree-appkit-context-menus-2026-12-03.tsv)

`Windows Focus Baseline.pro` の英語2×で、ドックと浮動TreeのSort Tree・Import、右クリック、子と親のEsc、診断を確認した。ドックのファイルサイズ順とファイル名順、Shift＋F10でのRename、保存と別起動を確認した。保存SGPのSHA-256は先行と同じ `3e4d93c613c893fc16c5a65e2b8a0c55e6bc345a3ca26f7a0ec4c87f91026b24`。日本語1×で親子メニューの初回描画失敗から復旧し、取消しを確認した。[ドック・浮動の実行資料](../../local/juce-retirement-dec01/appkit-project-tree-context-proof.vzzrf1/)
