# 外部依存

JUCEは`third_party/JUCE/`のGit submoduleを使用する。9.0.5、commit `d60b7a78030661574a615b586d9325ba7a7fa7dd`へ固定。取得は`git submodule update --init --recursive`。利用条件とnoticeは[THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md)を参照する。

他の依存も採用版・取得方法・利用条件を記録する。同じ依存を複数の方法で取得したり、各モジュールへ別コピーを置いたりしない。ライセンスの方針と技術選定は[採用記録](../docs/decisions/0001-technology-stack.md)を参照する。
