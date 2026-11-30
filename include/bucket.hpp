#pragma once

class Bucket {
	private:
	public:
		void listBucket();
		void createBucket();
		void deleteBucket();
		void headBucket();
		void getBucketRegion();
		void listObjectsV2(); // v2
		void listObjects(); // legecy
}
