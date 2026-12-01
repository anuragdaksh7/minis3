build

```sh
cmake -B build
cmake --build build
```

commands
```sh
curl http://localhost:8080 -> list all
curl -i -X PUT http://localhost:8080/<bucket_name> -> create bucket
curl -i -X DELETE http://localhost:8080/<bucket_name> -> delete bucket
```
