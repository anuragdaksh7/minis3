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

const key = `hello-${Date.now()}.txt`;
const written = await s3.write(key, "hello from bun!");
console.log(`wrote ${written} bytes to ${bucket}/${key}`);

const objects = await s3.list();

const file = s3.file(key);

const content = await file.text();

console.log("Downloaded content:", content);

console.log(objects);
