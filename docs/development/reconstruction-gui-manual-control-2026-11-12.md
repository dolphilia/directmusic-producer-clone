# GUI-04D Controlling SegmentとCut Off

2026-11-12（日本時間）。Secondary枠の試聴設定にControlling Segmentと3種類のCut Offを接続した。画面とラベルは同梱Help（D）を参照した。制御トラックの扱いと無効化の範囲はDirectX SDK（D）を根拠にした。[Secondary設定のHelp図](../../legacy/windows/docs/analysis/original-gui/figures/ui13-transport-help-secondary-options.gif) · [Control Segments](https://documentation.help/DirectMusic/controlsegments.htm) · [DMUS_SEGF_FLAGS](https://documentation.help/DirectMusic/documentation.pdf)

## 実装

- Controlling Segmentを指定した枠は、既存のSegment Triggerと同じ音声コールバック内でTempo・拍子・Chord・Command・Muteを供給する。制御トラックがない素材は通常のSecondaryとして試聴する。制御側にない値はPrimaryから補い、Primaryの明示拍子を優先する。複数の制御セグメントでは後に始まった有効な制御セグメントを使う。枠が止まると次に有効な制御元へ戻る。
- Don't Cut Offは保持音を維持する。Don't Cut Off Secondary SegsはPrimaryの保持音を解放する。Cut Off (Regenerate 2ndary Segs)はPrimaryと他のSecondaryの保持音を解放し、各枠の時計と以降のイベント処理を継続する。Wave項目のDon't Cut Offは既存の無効化規則に従う。Cut Offは制御開始時に適用する。
- Quick Response、After Prepare Time、境界とAlign、枠別Stop、全体Stopに接続した。単独の制御枠もカウントインとメトロノームを使える。主な手動設定はJAZPのMac拡張 `LIST pbmk` の第2版へ保存する。第1版の既存BookmarkはControlling Segmentオフの設定で読み戻す。元のSegmentの境界は保持する。[前工程のBookmarks](reconstruction-gui-bookmarks-2026-11-12.md) · [レンダラー](../../modules/engine/src/renderer.cpp) · [Project形式](../../modules/formats/src/project.cpp)

## Releaseの照合

作業コピーの `Control Audition.pro` に120 BPMのHost、右に定位するPeer、60 BPM・3/8のConductorを用意した。Hostには明示的な4/4があり、再生中にその拍子を保持した。初期状態の4枠を確認し、1枠目にPeer、2〜4枠目にConductorを選んだ。3つのCut Offを各枠に確定し、4枠目の変更を一度取り消した。 `Control Modes` をSave Projectで保存し、別起動のRecallで4枠とすべての設定を確認した。

| 操作 | 画面と音声の結果 |
| --- | --- |
| 2枠目のDon't Cut Off | After Prepare Time後のBeatで60 BPMに切り替わり、HostとPeerは左右とも保持された。枠別Stop後に120 BPMへ戻り、Peerは継続した |
| 3枠目のDon't Cut Off Secondary Segs | 60 BPMへの切替と同じ演奏で、Host開始から192,000 frames（4秒）の時点に左だけが無音になった。Peerの右は保持された |
| 4枠目のCut Off (Regenerate 2ndary Segs) | Host開始から240,000 frames（5秒）でPeerの右が無音になった。画面上ではPeerの枠と時計が継続し、Panicで全枠が停止した |

48 kHz／256 framesのCore Audioで演奏を収録した。独立WAV解析で最終試行の左右PCM値が `(3634, 2601) → (0, 2601) → (0, 0)` と変わることを確認した。収録には、GUI検証の照合条件を調整する前に24秒の素材を最後まで流した試行も含まれる。ファイルを前回の保存先から今回の証拠ディレクトリへ複製した。RIFFを独立に読み、4枠のフラグと参照GUIDを照合した。SGP、WVP、合成元WAVの7件のSHA-256は一致した。[検証素材とログ](../../local/evidence/gui04d-control/) · [独立照合結果](../../local/evidence/gui04d-control/verified.json)

自動試験では、準備期限後のBeat、3種類の保持音、共有拍子、個別Stop、Primaryのみの停止・再開とカウントイン中の継続、全体Stopによる予約取消し、単独の3拍カウントインを確認した。制御プランの公開・停止・回収を音声コールバックと並行して検査し、コールバック内の割り当て・解放は0件だった。Debug／ReleaseのCTest各142件、core ASan／UBSan 141件、core TSanの対象2件が成功した。原版の再実行、物理MIDIと音響録音・聴取は未確認。[Transportの自動試験](../../tests/transport_tests.cpp) · [Bookmarkの互換試験](../../tests/core_tests.cpp)
