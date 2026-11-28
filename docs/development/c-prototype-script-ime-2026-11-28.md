# C版プロトタイプのScript Sourceと日本語IME

2026-11-28（日本時間）。Scene ControllerをProject Treeで開き、C17のScript Sourceビューで編集できるようにした。表示、文字単位のクリック位置、選択範囲、IMEの候補位置はReskiaの行組版を使う。AppKitの `NSTextInputClient` とCの編集バッファの間でUTF-16とUTF-8の文字位置を変換する。候補の選択と確定はOSが扱い、確定した編集は入力欄のUndo／Redo、文書へ適用した変更は文書のUndo／Redoに記録する。

## 展開候補と入力

ANGLE有効のRelease候補 `relocated-08` を別の場所へ展開した。arm64、バンドルの署名、CTest 157件を確認した。実行ファイルのSHA-256は `3805adb5d7af233bd17eed785a1674c3f3d0d73995005fbd0d6759cb38f5cea3`、依存は描画・音声試験と同じ固定版を使用した。S5の `Script Audition Proof.pro` を素材とともに複製し、Scene Controllerの開始SPPがG-19と同じ `b3875ca5262032e51d05de6137e4d062dda41c0ceaf940a0ad8912a0eb00aea1` であることを確認した。 [バンドルのハッシュ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-08/bundle.sha256) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-08/ctest.log) · [入力のハッシュ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-08/input.sha256) · [G-19の比較方法と保存物](rust-reconstruction-script-viewport-2026-11-28.md)

## 操作と比較結果

1. Retina 2倍・明示CPUの1280 ptと、明示GPUの900 ptで別の作業コピーを開いた。TreeのScene Controllerをダブルクリックし、末尾へスクロールして44行目の `preserved` を選択した。`nihongo` をキーで入力してSpaceで候補を表示し、Escで取り消した。保存しても元のSPPと全バイトが一致した。 [CPUでの変換候補](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-08/script-cpu-1280-conversion.png)
2. 同じ位置で `kakuninzumi` を入力し、SpaceとEnterで「確認済み」を確定した。入力欄内のUndoで元の単語と選択範囲へ戻り、Redoで確定した語が復帰した。Control＋Shift＋Rで「確認」を再変換し、スクロール後の選択語の直下にOSの候補が表示された。Escで再変換を取り消し、変更を保持した。 [Undoの画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-08/script-cpu-1280-undo.png) · [GPUでの再変換](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-08/script-gpu-900-reconversion.png) · [Appleの再変換ショートカット](https://support.apple.com/en-mide/guide/japanese-input-method/jpim10263/mac)
3. Cmd＋Sで保存した2本のSPPがG-19の現行C++保存物と全バイト一致した。SHA-256は `809897a35933f924c2bb338e105658ff440448068e36794ce686f16ec1963afa`。独立したRIFF読取で変更は1箇所、CRLFは45組、参照素材5件は入力と全バイト一致した。CPUとGPUでそれぞれ別起動して末尾の保存値を表示した。別コピーでは44行目の末尾でEnterを押してCRLFを1組追加し、GPUで別起動して空行を照合した。 [手順とRIFF比較コード](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-08/script-check.py) · [結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-08/script-check.log) · [空行の別起動後](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-08/newline-reopened.png)

## Close Studyの名前欄

展開候補 `relocated-10` のCPUとGPUをそれぞれ900 pt・Retina 2倍で開いた。Alphaを前面に置いたままTreeでBravoを選び、Propertiesの名前欄で `nihongo` を入力した。候補は名前欄の直下に表示された。Escで取り消して保存すると両SGPが開始時と全バイト一致した。続けて「日本語」を確定し、Alphaを前面にしたまま保存するとBravoのファイルは開始時のまま、Alphaの音符は保持された。Alphaの参照内には編集先の表示名の更新があった。Bravoを前面に切り替えて保存すると、CPUとGPUのBravo SGPが同じSHA-256 `650e61754c05a8834cf728619bc7d2ff718e133d97e1cde18dcb82bdbeee0bd6` になった。

名前欄でControl＋Shift＋Rを押して再変換候補が表示されることを確認し、取消し後も保存値を保持した。両モードで別起動し、Projectから「日本語」を開いた。試験後に入力ソースを元へ戻した。 [操作と独立した音符比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-10/name-check.py) · [試験結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-10/name-check.log) · [GPUでの名前欄の再変換](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-10/name-gpu-reconversion.png) · [GPUでの別起動](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/c-prototype-2026-11-28/relocated-10/name-gpu-reopened.png)
