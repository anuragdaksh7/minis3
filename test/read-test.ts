const bucket = "photos"
if (!bucket) {
  console.error("usage: bun index.ts <bucket>");
  process.exit(1);
}

const s3 = new Bun.S3Client({
  accessKeyId: "minioadmin",
  secretAccessKey: "minioadmin",
  endpoint: "http://localhost:8080",
  bucket,
  region: "us-east-1",
});

const key = `hello-1796410246527.txt`;
const file = s3.file(key);

const content = await file.text();

console.log("Downloaded content:", content);

