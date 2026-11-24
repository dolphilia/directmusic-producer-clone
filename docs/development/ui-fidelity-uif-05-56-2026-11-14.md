# UIF-05-56 Close ProjectのWave保存確認と再読込

## 原版の観測

O。Loop and Release、上下のLock、赤いSelection 47,098〜49,997を表示した状態でClose Projectを選ぶと、`The Wave 'SfxCow.wvp' has been modified. Save changes?` と表示した。ボタンはYes、Yes All、No、No All、Cancelの順。Yesで閉じて開き直すと、Loop and Releaseと25,541〜42,921、Length 17,381は復元された。両Lockはオフ、Selectionは0〜0、Length 1で、赤帯は消えた。原版画像2枚を目視し、明示保存とYes後のWVPが同一という結果は調査記録を参照した。[原版の保存確認](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-58-close-save-prompt.jpg) · [原版の再読込](../../legacy/windows/docs/analysis/original-gui/figures/waveoptions-61-reopened-wave.jpg) · [原版の保存値の調査](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-editor-loop-options.md#保存で復元される値とエディターの状態)

## macOS Release版の変更と照合

L。前回と同じ画面状態でWaveを明示保存してから閉じると、修正前はProject名を示す3ボタンの確認だった。既存のWVPを同じパスに同じ内容で保存し、Projectの参照情報の更新を待っている場合に、Close Projectの文書別確認でWaveを選べるようにした。YesはWaveと参照情報を既存の一括保存処理で確定する。今回確認できた原版の操作順を適用し、上下のLockや選択だけでWVPに書き込む項目は追加していない。原版内部で確認が必要になった条件は未特定。[修正前の確認](../../local/evidence/ui-fidelity/UIF-05-56/before-prompt.jpg) · [文書の保存処理](../../modules/project/src/session.cpp#L197) · [回帰試験](../../tests/core_tests.cpp#L279)

L。1280／900 ptの別プロセスで、Snap To Zeroオフ、上下Lockオン、Selection 47,098〜49,997を設定し、⌘Sで明示保存した。File → Close Projectでは両幅でWave名と5つのボタンが出て、Yesに初期フォーカスがあった。1280 ptではCancelで赤帯を保持した後にYesをクリックし、900 ptではReturnで確定した。閉鎖後はTreeとWave子窓が消えた。File → Open Projectからそれぞれ同じプロセスで開き直し、Loop and Releaseと範囲の復元、両Lockオフ、Selection 0〜0、Length 1と赤帯の消失を確認した。Snap To Zeroはオフ、Best Loop Endは有効だった。900 ptでは選択帯を見せるため保存前に横スクロールし、再読込後は先頭表示へ戻った。原版の保存確認画像は浮動Propertiesも表示している。MacではPropertiesを閉じてから保存確認を採取した。[1280 ptの保存確認](../../local/evidence/ui-fidelity/UIF-05-56/main-prompt.jpg) · [900 ptの保存後の空画面](../../local/evidence/ui-fidelity/UIF-05-56/narrow-closed.jpg) · [再読込したProperties](../../local/evidence/ui-fidelity/UIF-05-56/narrow-reopened-props.jpg)

修正して受入。保存前・明示保存後・Yes後のWVPは両幅で全バイト一致し、Yesでファイルが置き換わったことをinodeで確認した。両SGPも入力と同一。MacのPROではWVP参照の時刻とサイズ、および参照上の名前が `SfxCow` から `Wave` に更新された。同じパス・GUIDから再読込でき、エディター上の名前はSfxCowだった。900 ptでは再読込直後に閉じると確認なしで閉じられた。Release CTest 145件成功。[PCM・参照・プロセスの検証](../../local/evidence/ui-fidelity/UIF-05-56/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-56/ctest-release.log)
