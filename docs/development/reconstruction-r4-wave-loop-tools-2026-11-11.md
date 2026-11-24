# R4：Waveのゼロ交差・ループ終端探索・複製（2026-11-11）

Wave窓のLoop Toolsと波形の右クリックメニューから、Snap to Zero、Find Best Loop End From Selection、Clone Loopを操作できる。波形にフォーカスした状態ではShift+F10で同じメニューを開く。Snapの既定ONと窓間共有、連続Cloneで元の区間だけを使う挙動は、原版Helpを参照した旧版の記録に合わせた（L）。接続誤差の計算は再構築側の規則（I）。[旧ループ編集記録](../../legacy/windows/docs/analysis/ui-wave-loop-tools-2026-10-09.md)、[旧終端探索記録](../../legacy/windows/docs/analysis/ui-wave-best-loop-2026-10-10.md)

## 操作

- Snap to Zeroを有効にすると、波形選択の確定時、Set Loop From Selection、Cut／Copy／Delete、Pasteの挿入位置で最寄りのゼロ交差にそろえる。8／16-bit PCMの全チャンネルでゼロまたは符号反転するフレーム境界を使う。同距離なら早い側を選び、交差がなければ元の位置を使う。Wave先頭と末尾は明示指定できる。選択両端が同じ位置になると空範囲になる。Snapの切替は開いているWave窓で共有し、文書履歴には入らない。
- ループの始点を残して終端だけを調整するには、終端の候補を含む範囲を選び、Find Best Loop End From Selectionを使う。範囲内のフレーム境界で、ループ始点の前後と終端の前後のPCM差を全チャンネルで比較する。同点は早い候補を採る。数値入力の探索範囲はそのまま使う。同じ終端を選んだ場合は履歴を作らない。
- Clone LoopはWSMPループのPCMをループ末尾へ挿入し、その分だけループを延ばす。連続実行時は最初の区間を再使用する。PCM・ループ・位置メタデータと複製元の状態を一緒にUndo／Redoできる。別の実編集で新しい複製系列になり、保存や窓の開閉では継続する。ファイルから開き直すと、その時点のループが新しい複製元になる。
- Cloneはcue／ltxt／fact／独立SMPLの位置を既存のPCM挿入規則で補正する。終端探索はWSMPの終端を変更する。Segment Wave Trackのsource offsetや明示loopは独立した配置で、既存の参照検査を適用する。

## 検証

- Debug／Release CTest各72件、core ASan／UBSan 71件が成功。追加した`wave_loop_tools`で全チャンネルの交差、同距離／同誤差の扱い、空／DC PCM、探索範囲の境界、連続Clone、編集後／別起動時の複製元、Undo／Redoと拒否時の保全を検証した。`wave_render`では2回Cloneしたステレオループの前後8,192 framesを左右とも同一と照合し、複製後の複数の周回を含めた。
- Apple M1 Pro、macOS 15.6.1のRelease GUIで、同じクリック位置がSnap有効時は24,032、無効時は24,048〜24,049になることを確認した。無効化は別のステレオWave窓にも反映された。19,000〜22,000の探索では始点12,000を保ち、独立計算と同じ21,413を終端に選んだ。
- 終端調整をUndoし、9,000 framesの元ループを2回Cloneした。途中で保存し、Undo／RedoとUndoからの再複製を確認した。最終保存は66,000 frames、WSMP開始12,000・長さ27,000。独立RIFF検査でPCM全バイト、WSMP、未知chunk、元のSegment・DLS・他のWave、Project参照を照合した。
- 別起動で保存したWaveを試聴し、ProjectでもWaveとDLSを再生した。48 kHzのCore Audio callbackで発音、停止時のpeak 0、再開を確認した。ループ周回のサンプル照合はオフラインで実施した。音響録音・聴取および原版の新たな動的比較は未実施。

作業コピー、`audit.py`、`independent-audit.json`、`reopened-wave.json`、`reopened-project.json`、試験ログは`local/evidence/r4-wave-loop-tools/`に保存した。Wave Trackの複数選択、動的Variation・lock・streaming、R2のTimeline操作回帰、R5以降は継続する。
