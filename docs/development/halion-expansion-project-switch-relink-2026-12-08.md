# HALion試聴中のProject切替とSonic 7の再リンク

2026-12-08。macOS 15.8.3 arm64、JUCE 9.0.5、HALion 7／HALion Sonic 7 VST3 7.5.10.1206。現行Releaseと同じブラウザー、参照点検、保存、音声処理を使う検証用アプリで操作した。試聴の発音と読込要求を観測する処理を加え、指定した状態になった時点で通常のProjectを開く処理を呼び出した。[連携拡張計画](../plans/macos-halion-integration-expansion-plan.md#3-音色の試聴とproject移行)

## 試聴中に別のProjectを開く

両製品で **Drawbar Organ** が発音している途中に別Projectを開いた。準備中の試験では、同じ音色が発音した後で **Electric Grand Piano** を選び、2件目の読込要求が届いて発音が始まる前に切り替えた。保存確認では **Discard** を選んだ。切替後はブラウザーが閉じ、試聴が解除された。両Projectには別のSegmentを使い、切替先が音源の復元を終えてから、無音と通常再生を順に確認した。

| 製品 | 切替時点 | 切替先の停止中に確認したcallback数 | 停止中の非ゼロ増加 | 切替先の再生時のブロックピーク |
| --- | --- | ---: | ---: | ---: |
| HALion 7 | 試聴が発音中 | 138 | 0 | 0.162 |
| HALion 7 | 次の試聴を読込中 | 1,018 | 0 | 0.171 |
| Sonic 7 | 試聴が発音中 | 137 | 0 | 0.095 |
| Sonic 7 | 次の試聴を読込中 | 1,018 | 0 | 0.102 |

読込中のケースでは復元後に約10.8秒観測した。すべてのケースで切替元のProject、Segment、単体Programは試聴前とバイト一致した。

## 同名の工場音色をライブラリで選ぶ

HALion 7のBandから `Reaching Out` を検索すると、**Anima** の **Keyboard / Other** と **Eagle** の **Piano / A. Piano** が別々の行に表示された。両方を独立したProjectコピーで選び、callbackで試聴の発音を確認した。**Choose** と保存の後、Segmentにそれぞれのライブラリ名と対応する別のMediaBay URIが入った。Sonic 7の工場音色の選択はProjectに登録されたGM音色が対象である。[Animaの照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-project-switch.lOBHv1iz/duplicate-Anima-observed/verified.json) · [Eagleの照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-project-switch.lOBHv1iz/duplicate-Eagle-observed/verified.json)

BandとSequenceの音色メニューで **HALion Programs…** の末尾が文字化けしていたため、メニューに渡す文字列をUTF-8として読み込むよう修正した。修正後にmacOSのアクセシビリティ操作を使い、SequenceのPChannel 1の音色ボタンから正しく表示された **HALion Programs…** を選んだ。名前検索と **Category** を組み合わせると目的の1行だけになった。AnimaとEagleの両方で試聴の発音と別の識別子の保存を照合した。修正後のReleaseでもCTest 163件が通過した。[Sequenceのメニュー操作](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-project-switch.lOBHv1iz/sequence-menu/sequence-menu.log) · [Animaの照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-project-switch.lOBHv1iz/sequence-menu/sequence-duplicate-Anima-observed/verified.json) · [Eagleの照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-project-switch.lOBHv1iz/sequence-menu/sequence-duplicate-Eagle-observed/verified.json) · [修正後のCTest](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-project-switch.lOBHv1iz/sequence-menu/menu-fix-ctest.log) · [追試のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-project-switch.lOBHv1iz/sequence-menu/SHA256SUMS)

## Sonic 7の参照点検から再リンクする

参照点検の画面で、登録済みGM 001、GM 129のドラムキット、単体Programの欠落、工場ライブラリの欠落を確認した。**Search Folder** から開くmacOSのフォルダ選択で `Recovery` を指定した。互換の同名ファイルが **A** と **B** の2件表示され、別製品の対照は候補から除外された。

SegmentのPChannel 16で **B** を選ぶと、同じ行が **Relink queued** になった。取消し後はProjectが変更済みにならず、Project、Segment、2件のBandがすべてバイト一致した。再度同じ行で **B** を選んで適用・保存すると、Segmentは `Recovery/B/Sonic Organ.vstpreset` を参照した。対象外の2件のBandはバイト一致した。

保存したProjectをもう一つのフォルダに複製し、候補BのProgramだけを同じ相対パスに置いた。通常Releaseを別起動すると、48 kHz Core Audio callbackでPChannel 16のオルガンが鳴る時刻のピークは0.132だった。演奏全体のピークは0.391で、先行試験の同じProgramと同じ値だった。通常Releaseの全CTest 163件が通過した。[再生と保存内容の照合](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-project-switch.lOBHv1iz/relink-reopened/verified.json) · [Project、ログ、callback収録](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-project-switch.lOBHv1iz) · [CTest](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-project-switch.lOBHv1iz/ctest-release.log) · [保管資料のチェックサム](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-12-08/scratch/halion-project-switch.lOBHv1iz/SHA256SUMS)
