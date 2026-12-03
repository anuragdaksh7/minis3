CREATE TABLE bucket (
	id         BIGSERIAL PRIMARY KEY,
	name       VARCHAR(63) NOT NULL UNIQUE,
	region     TEXT NOT NULL DEFAULT 'us-east-1',
	created_at TIMESTAMPTZ NOT NULL DEFAULT now()
);

CREATE TABLE object (
	id                  BIGSERIAL PRIMARY KEY,
	bucket_id           BIGINT NOT NULL REFERENCES bucket(id) ON DELETE RESTRICT,
	key                 VARCHAR(1024) NOT NULL,
	etag                TEXT NOT NULL,
	size                BIGINT NOT NULL CHECK (size >= 0),
	content_type        TEXT,
	content_encoding    TEXT,
	content_language    TEXT,
	content_disposition TEXT,
	user_metadata       JSONB NOT NULL DEFAULT '{}',
	storage_class       TEXT NOT NULL DEFAULT 'STANDARD',
	last_modified       TIMESTAMPTZ NOT NULL DEFAULT now(),
	UNIQUE (bucket_id, key)
);
