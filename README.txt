GITHUB'A YUKLEME (klasor yok, hepsi duz dosya):
1) Yeni repo ac -> "uploading an existing file" -> bu klasordeki TUM dosyalari (build.yml.txt haric de olur) surukle-birak.
   (.gitignore gizli dosya, yuklenmese de sorun degil)
2) Repoda "Add file > Create new file" -> dosya adi kutusuna tam olarak:  .github/workflows/build.yml
   (slash yazinca klasorler otomatik olusur) -> build.yml.txt icindeki yazinin hepsini yapistir -> Commit.
3) mod.json icindeki "id" ve "developer" alanini kendi adinla degistir.
4) Actions > Build Geode Mod > Run workflow -> bitince "Build Output" artifact'ini indir -> .geode dosyasi cikar.
