# GUI-02 子ウィンドウの最小化・復元

2026-11-11 JST。原版5.3.0.900のSEG-02（O）と、Apple M1 Pro・macOS 15.6.1のRelease（L）を照合した。Macの入力は[GUI-01の合成Project](reconstruction-gui-baseline-2026-11-11.md)と同じ構成にし、Segment1のPart 2に第11小節の選択を追跡する音符を追加した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-02-mdi.md)

| 原版の画面 | Macでの操作と結果 |
| --- | --- |
| [子を最小化](../../legacy/windows/docs/analysis/original-gui/figures/mdi-14-minimized.jpg) | Segment1を最小化すると、作業領域の左下に復元・閉じる操作が出る。Segment2が前面に出て親タイトルと次回Primaryが切り替わった。再生中のSegment1は演奏位置を進め続けた |
| [子を復元](../../legacy/windows/docs/analysis/original-gui/figures/mdi-15-restored.jpg) | Segment1を作業領域内でドラッグした後に最小化・復元し、直前の外枠位置と大きさ、Part 2、第11小節（30,720 ticks）、選択済みのC5の表示を確認した |
| [子を最大化](../../legacy/windows/docs/analysis/original-gui/figures/mdi-16-child-maximized.jpg) | 編集領域に広がり、親タイトルに `[Segment: Segment1]` が付き、メニュー行の右端に最小化・復元・閉じるボタンが並んだ。左のProject TreeからSegment2へ切り替えると最大化が引き継がれ、通常枠に戻してもSegment2が操作対象のままだった |

2文書を最小化して復元操作を個別に表示した。最小化したSegment2を閉じ、Segment1だけを復元してから、最大化中の閉じるボタンで閉じた。両方のSegmentはProject Treeに残った。最大化中に表示外となる文書の操作はアクセシビリティツリーから外れる。[子窓の状態管理](../../apps/desktop/src/appearance/Workspace.cpp) · [メニューと親ウィンドウ](../../apps/desktop/src/Main.cpp)

複数の最小化枠は下端に並べ、幅が足りない場合は横スクロールする。全ての編集窓が最小化された場合、編集対象は空になり、最後に選んだPrimaryはTransportに残る。複数最小化時の原版の並べ替え操作や端・角ごとの厳密なリサイズ条件は未照合。

Projectと2つのSegmentのSHA-256は操作の前後で一致した。Core Audioの48 kHz callbackで、操作を含む再生の最大振幅は0.141486だった。音響録音・聴取は未実施。DebugとReleaseのCTestは各125件、core ASan／UBSanのCTestは124件が成功した。合成入力、生成コード、ハッシュ、起動時PNG、callbackとCTestのログは `local/evidence/gui02-mdi/` にある。

次はInfoのVersion／GUID、取消し・履歴・参照整合性と、原版とのProperties項目配置の差を扱う。[原版GUI照合計画](../plans/original-gui-fidelity-plan.md)
