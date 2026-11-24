# UIF-05-66 SfxCowのVariation所属とPartの単独表示

## 原版の観測

O。Wave PropertiesのVariationsでSfxCowの1だけを外すと、2〜32がチェック済みで、Partが全表示の間は波形が残る。Partの番号1をダブルクリックすると1だけが表示対象になり、SfxCowは消える。番号列の左の細いバーで全表示に戻せる。再起動後のPropertiesでも1だけが外れており、保存値の所属マスクは `0xFFFFFFFE`。操作中と再起動後の3枚を個別に目視した。[所属解除](../../legacy/windows/docs/analysis/original-gui/figures/wave-37-item-exclude-one.jpg) · [1の単独表示](../../legacy/windows/docs/analysis/original-gui/figures/wave-39-isolate-one.jpg) · [原版の再起動後](../../legacy/windows/docs/analysis/original-gui/figures/wave-83-reopen-cow-variations.jpg) · [原版の操作と保存値](../../legacy/windows/docs/analysis/original-gui/seg-14-wave-track-editing.md#表示する-variation-と項目の所属)

## macOS Release版の変更と照合

L。変更前は、Propertiesで1を外しても、Apply Placementを押さずに閉じると1の単独表示に波形が残った。浮動Propertiesのチェックを押した時点で項目の所属を文書履歴に記録し、表示対象から外れた項目の選択も解除する。番号列の左に全表示／全解除のバーを置いた。Partの表示を1に絞る操作には既存のダブルクリックを使う。[以前の単独表示](../../local/evidence/ui-fidelity/UIF-05-66/before-solo.jpg) · [所属編集](../../apps/desktop/src/editors/WaveEditor.cpp) · [Partの表示切替](../../apps/desktop/src/editors/Timeline.cpp)

L。1280／900 ptでApply Placementを押さずに所属を変更した。全表示では波形が残り、1の単独表示では消え、左のバーで全表示に戻すと第3小節に再表示された。900 ptでは単独表示のまま終了し、別プロセスで波形が隠れた状態を復元。全表示に戻して開いたPropertiesで、1だけが外れていることを確認した。[1280 ptの全表示と単独表示](../../local/evidence/ui-fidelity/UIF-05-66/wide-comparison.jpg) · [900 ptの全表示への復帰](../../local/evidence/ui-fidelity/UIF-05-66/narrow-comparison.jpg) · [別起動で復元した所属](../../local/evidence/ui-fidelity/UIF-05-66/reopen-excluded.jpg)

L。両幅のSegment1.sgpは前回の保存版に対して、`waih` の所属マスクだけが `0xFFFFFFFF` から `0xFFFFFFFE` に変わった。既存の20依存文書は全バイト一致。MacではPartの表示マスクを文書別のView設定に保存する。既存のWaveテストで、無効な所属変更の拒否、編集対象外のビットとRIFFデータの保持、所属を外したVariationが再読込後の再生対象から外れることを確認した。Release CTestは145件成功。このケースの発音検証はオフラインの再生クリップ検査で行った。[画面と保存値の独立検査](../../local/evidence/ui-fidelity/UIF-05-66/verification.json) · [Release CTest](../../local/evidence/ui-fidelity/UIF-05-66/ctest-release.log)

所属の即時反映、単独表示、全表示への復帰と保存・再読込を修正して受入。Macでは選択解除後に再表示された波形は既存の青色になる。最後の1件の所属は維持する。全解除時の挿入可否とMerge VariationsはUIF-05-67で原版と照合する。
