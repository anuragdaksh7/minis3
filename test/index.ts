const s3 = new Bun.S3Client({
  accessKeyId: "minioadmin",
  secretAccessKey: "minioadmin",
  endpoint: "http://localhost:8080",
  bucket: "photos",
  region: "us-east-1",
});

const objects = await s3.list();

console.log(objects);
