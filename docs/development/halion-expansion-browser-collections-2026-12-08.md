# HALion音色ブラウザーの使用中・最近・お気に入り

2026-12-08。BandとSequenceの共通ブラウザーに **Used in Project**、**Recent**、**Favorites** を追加した。使用中の一覧は作業中のProject文書から保存済みの音色参照を集める。最近とお気に入りは製品別の利用者設定に保存する。最近は確定した音色の新しい順で最大32件。お気に入りの追加・解除はその場で反映する。[ブラウザー](../../apps/desktop/src/editors/HalionProgramBrowser_mac.mm) · [BandとSequenceの共通入口](../../apps/desktop/src/Main.cpp) · [利用ガイド](../guides/halion/sounds.md)

音色の種類とURIまたはファイルパスで照合する。同名の音色は、既存のLibrary列と行のツールチップで区別できる。新しい一覧でも従来の検索・分類を使う。ライブラリやファイルが見つからない保存項目には欠落を表示し、確定操作を無効にする。削除された音色のお気に入り登録は解除できる。

HALion 7とHALion Sonic 7のVST3 7.5.10.1206を使い、通常のブラウザーを組み込んだ検証用アプリをそれぞれ別起動した。BandからBright Acoustic Pianoを検索し、お気に入りに追加してから選択・保存した。起動し直すと、同じ音色が使用中・最近・お気に入りの各一覧に表示された。お気に入りを解除すると一覧が空になり、Cancel後もBandはBright Acoustic Pianoを保持した。今回はBand側の入口を操作した。Releaseのビルドと全CTest 161件が通過した。[HALion 7の操作ログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-outputs.cMYher/browser/full/reopen.log) · [Sonic 7の操作ログ](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-outputs.cMYher/browser/sonic/reopen.log) · [全CTest](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-expansion-outputs.cMYher/ctest-browser.log)
