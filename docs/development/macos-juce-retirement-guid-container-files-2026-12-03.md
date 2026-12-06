# Edit GUIDとAdd/Remove Container FilesのAppKit窓

Edit GUIDとAdd/Remove Container Filesの親子窓をAppKit所有にした。既存のReskia面は本文を描き、GUIDの生成・参照更新とContainerの所属編集は既存の処理を使う。両窓のタイトルドラッグは共用のAppKit窓に接続した。[Edit GUID](../../apps/desktop/src/editors/ProducerProperties.cpp) · [Container Files](../../apps/desktop/src/editors/ObjectGraphEditor.cpp)

先行は `59ad9ff8…`。署名展開候補の実行ファイルは `bf569c2e57369d9bc2b54e822eca52f2d9dd57f7a76fb4e8fc24db918016637c`、ZIPは `da998fac223b6d08b150e7028b75a44b99fae38025c500dfabc7e5038ab8a3a1`。標準160件と比較159件のCTestが通過した。保管先で候補253ファイルと試験資料526ファイルのハッシュ、展開アプリの署名を照合した。[保管台帳](../../local/external-storage/juce-retirement-guid-container-files-2026-12-03.tsv)

- Edit GUIDの英語2×で生成前の無効なOK、読取り専用GUIDの選択、Tab、生成後のEsc、フォーカス復帰と初回描画失敗からの復旧を確認した。親子窓のスクリーンショットはダイアログの矩形から切り出し、診断PNGはアプリの `--snapshot-guid` で採取した。日本語1×のSegmentでも生成・取消しと初回復旧を確認し、試験後に2×へ戻した。
- ToolGraphで生成したGUIDを確定し、UndoとRedo後の保存、別起動を確認した。独立RIFF検査ではTGPのroot GUID 16バイトと、Projectの `filh` が保持する対象の参照GUIDおよび保存時刻が変わった。
- Container Filesの英語2×でSort By、EmbedとReferenceの追加・削除、Reset、親のEsc、Return確定・保存、Undo／Redoと別起動を照合した。Scene ControllerをReferenceへ追加した保存COPのSHA-256は先行と同じ `7bab0cfcd04e092961e8d7e42a923ec210dd0ba9bd5df95099c05d8441832aef` だった。日本語1×で初回描画失敗から復旧し、英語2×では診断PNGを採取した。Script ContentとSegment LinksからもSort Byを操作し、親の取消しで素材を保持した。
