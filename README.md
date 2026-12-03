build (MSYS2 ucrt64: `pacman -S mingw-w64-ucrt-x86_64-libpqxx`)

```sh
cmake -B build
cmake --build build
```

commands
```sh
curl http://localhost:8080 -> list all
curl -i -X PUT http://localhost:8080/<bucket_name> -> create bucket
curl -i -X DELETE http://localhost:8080/<bucket_name> -> delete bucket
curl -v -X PUT http://localhost:9000/<bucket_name>/<object_key> \
  --data-binary $'\x00\x01\x02\x03\xFF\xFE\x80\x00'
```

database

```sh
docker compose up -d   # postgres on localhost:5432, user/password/db: minis3; schema from db/init.sql
```

The server connects to `MINIS3_DATABASE_URL`, defaulting to `postgresql://minis3:minis3@localhost:5432/minis3`.
