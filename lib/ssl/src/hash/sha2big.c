/*
 * Copyright (c) 2016 Thomas Pornin <pornin@bolet.org>
 *
 * Permission is hereby granted, free of charge, to any person obtaining 
 * a copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be 
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, 
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND 
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS
 * BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
 * ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include "inner.h"

#define CH(X, Y, Z)    ((((Y) ^ (Z)) & (X)) ^ (Z))
#define MAJ(X, Y, Z)   (((Y) & (Z)) | (((Y) | (Z)) & (X)))

#define ROTR(x, n)    (((uint64_t)(x) << (64 - (n))) | ((uint64_t)(x) >> (n)))

#define BSG5_0(x)      (ROTR(x, 28) ^ ROTR(x, 34) ^ ROTR(x, 39))
#define BSG5_1(x)      (ROTR(x, 14) ^ ROTR(x, 18) ^ ROTR(x, 41))
#define SSG5_0(x)      (ROTR(x, 1) ^ ROTR(x, 8) ^ (uint64_t)((x) >> 7))
#define SSG5_1(x)      (ROTR(x, 19) ^ ROTR(x, 61) ^ (uint64_t)((x) >> 6))

static const uint64_t IV384[8] = {
	BR_U64(0xCBBB9D5D, 0xC1059ED8), BR_U64(0x629A292A, 0x367CD507),
	BR_U64(0x9159015A, 0x3070DD17), BR_U64(0x152FECD8, 0xF70E5939),
	BR_U64(0x67332667, 0xFFC00B31), BR_U64(0x8EB44A87, 0x68581511),
	BR_U64(0xDB0C2E0D, 0x64F98FA7), BR_U64(0x47B5481D, 0xBEFA4FA4)
};

static const uint64_t IV512[8] = {
	BR_U64(0x6A09E667, 0xF3BCC908), BR_U64(0xBB67AE85, 0x84CAA73B),
	BR_U64(0x3C6EF372, 0xFE94F82B), BR_U64(0xA54FF53A, 0x5F1D36F1),
	BR_U64(0x510E527F, 0xADE682D1), BR_U64(0x9B05688C, 0x2B3E6C1F),
	BR_U64(0x1F83D9AB, 0xFB41BD6B), BR_U64(0x5BE0CD19, 0x137E2179)
};

static const uint64_t K[80] = {
	BR_U64(0x428A2F98, 0xD728AE22), BR_U64(0x71374491, 0x23EF65CD),
	BR_U64(0xB5C0FBCF, 0xEC4D3B2F), BR_U64(0xE9B5DBA5, 0x8189DBBC),
	BR_U64(0x3956C25B, 0xF348B538), BR_U64(0x59F111F1, 0xB605D019),
	BR_U64(0x923F82A4, 0xAF194F9B), BR_U64(0xAB1C5ED5, 0xDA6D8118),
	BR_U64(0xD807AA98, 0xA3030242), BR_U64(0x12835B01, 0x45706FBE),
	BR_U64(0x243185BE, 0x4EE4B28C), BR_U64(0x550C7DC3, 0xD5FFB4E2),
	BR_U64(0x72BE5D74, 0xF27B896F), BR_U64(0x80DEB1FE, 0x3B1696B1),
	BR_U64(0x9BDC06A7, 0x25C71235), BR_U64(0xC19BF174, 0xCF692694),
	BR_U64(0xE49B69C1, 0x9EF14AD2), BR_U64(0xEFBE4786, 0x384F25E3),
	BR_U64(0x0FC19DC6, 0x8B8CD5B5), BR_U64(0x240CA1CC, 0x77AC9C65),
	BR_U64(0x2DE92C6F, 0x592B0275), BR_U64(0x4A7484AA, 0x6EA6E483),
	BR_U64(0x5CB0A9DC, 0xBD41FBD4), BR_U64(0x76F988DA, 0x831153B5),
	BR_U64(0x983E5152, 0xEE66DFAB), BR_U64(0xA831C66D, 0x2DB43210),
	BR_U64(0xB00327C8, 0x98FB213F), BR_U64(0xBF597FC7, 0xBEEF0EE4),
	BR_U64(0xC6E00BF3, 0x3DA88FC2), BR_U64(0xD5A79147, 0x930AA725),
	BR_U64(0x06CA6351, 0xE003826F), BR_U64(0x14292967, 0x0A0E6E70),
	BR_U64(0x27B70A85, 0x46D22FFC), BR_U64(0x2E1B2138, 0x5C26C926),
	BR_U64(0x4D2C6DFC, 0x5AC42AED), BR_U64(0x53380D13, 0x9D95B3DF),
	BR_U64(0x650A7354, 0x8BAF63DE), BR_U64(0x766A0ABB, 0x3C77B2A8),
	BR_U64(0x81C2C92E, 0x47EDAEE6), BR_U64(0x92722C85, 0x1482353B),
	BR_U64(0xA2BFE8A1, 0x4CF10364), BR_U64(0xA81A664B, 0xBC423001),
	BR_U64(0xC24B8B70, 0xD0F89791), BR_U64(0xC76C51A3, 0x0654BE30),
	BR_U64(0xD192E819, 0xD6EF5218), BR_U64(0xD6990624, 0x5565A910),
	BR_U64(0xF40E3585, 0x5771202A), BR_U64(0x106AA070, 0x32BBD1B8),
	BR_U64(0x19A4C116, 0xB8D2D0C8), BR_U64(0x1E376C08, 0x5141AB53),
	BR_U64(0x2748774C, 0xDF8EEB99), BR_U64(0x34B0BCB5, 0xE19B48A8),
	BR_U64(0x391C0CB3, 0xC5C95A63), BR_U64(0x4ED8AA4A, 0xE3418ACB),
	BR_U64(0x5B9CCA4F, 0x7763E373), BR_U64(0x682E6FF3, 0xD6B2B8A3),
	BR_U64(0x748F82EE, 0x5DEFB2FC), BR_U64(0x78A5636F, 0x43172F60),
	BR_U64(0x84C87814, 0xA1F0AB72), BR_U64(0x8CC70208, 0x1A6439EC),
	BR_U64(0x90BEFFFA, 0x23631E28), BR_U64(0xA4506CEB, 0xDE82BDE9),
	BR_U64(0xBEF9A3F7, 0xB2C67915), BR_U64(0xC67178F2, 0xE372532B),
	BR_U64(0xCA273ECE, 0xEA26619C), BR_U64(0xD186B8C7, 0x21C0C207),
	BR_U64(0xEADA7DD6, 0xCDE0EB1E), BR_U64(0xF57D4F7F, 0xEE6ED178),
	BR_U64(0x06F067AA, 0x72176FBA), BR_U64(0x0A637DC5, 0xA2C898A6),
	BR_U64(0x113F9804, 0xBEF90DAE), BR_U64(0x1B710B35, 0x131C471B),
	BR_U64(0x28DB77F5, 0x23047D84), BR_U64(0x32CAAB7B, 0x40C72493),
	BR_U64(0x3C9EBE0A, 0x15C9BEBC), BR_U64(0x431D67C4, 0x9C100D4C),
	BR_U64(0x4CC5D4BE, 0xCB3E42B6), BR_U64(0x597F299C, 0xFC657E2A),
	BR_U64(0x5FCB6FAB, 0x3AD6FAEC), BR_U64(0x6C44198C, 0x4A475817)
};

static void
sha2big_round(const unsigned char *buf, uint64_t *val)
{

#define SHA2BIG_STEP(A, B, C, D, E, F, G, H, j)   do { \
		uint64_t T1, T2; \
		T1 = H + BSG5_1(E) + CH(E, F, G) + K[j] + w[j]; \
		T2 = BSG5_0(A) + MAJ(A, B, C); \
		D += T1; \
		H = T1 + T2; \
	} while (0)

	int i;
	uint64_t a, b, c, d, e, f, g, h;
	uint64_t w[80];

	br_range_dec64be(w, 16, buf);
	for (i = 16; i < 80; i ++) {
		w[i] = SSG5_1(w[i - 2]) + w[i - 7]
			+ SSG5_0(w[i - 15]) + w[i - 16];
	}
	a = val[0];
	b = val[1];
	c = val[2];
	d = val[3];
	e = val[4];
	f = val[5];
	g = val[6];
	h = val[7];
	for (i = 0; i < 80; i += 8) {
		SHA2BIG_STEP(a, b, c, d, e, f, g, h, i + 0);
		SHA2BIG_STEP(h, a, b, c, d, e, f, g, i + 1);
		SHA2BIG_STEP(g, h, a, b, c, d, e, f, i + 2);
		SHA2BIG_STEP(f, g, h, a, b, c, d, e, i + 3);
		SHA2BIG_STEP(e, f, g, h, a, b, c, d, i + 4);
		SHA2BIG_STEP(d, e, f, g, h, a, b, c, i + 5);
		SHA2BIG_STEP(c, d, e, f, g, h, a, b, i + 6);
		SHA2BIG_STEP(b, c, d, e, f, g, h, a, i + 7);
	}
	val[0] += a;
	val[1] += b;
	val[2] += c;
	val[3] += d;
	val[4] += e;
	val[5] += f;
	val[6] += g;
	val[7] += h;
}

static void
sha2big_update(br_sha384_context *cc, const void *data, size_t len)
{
	const unsigned char *buf;
	size_t ptr;

	buf = data;
	ptr = (size_t)cc->count & 127;
	cc->count += (uint64_t)len;
	while (len > 0) {
		size_t clen;

		clen = 128 - ptr;
		if (clen > len) {
			clen = len;
		}
		memcpy(cc->buf + ptr, buf, clen);
		ptr += clen;
		buf += clen;
		len -= clen;
		if (ptr == 128) {
			sha2big_round(cc->buf, cc->val);
			ptr = 0;
		}
	}
}

static void
sha2big_out(const br_sha384_context *cc, void *dst, int num)
{
	unsigned char buf[128];
	uint64_t val[8];
	size_t ptr;

	ptr = (size_t)cc->count & 127;
	memcpy(buf, cc->buf, ptr);
	memcpy(val, cc->val, sizeof val);
	buf[ptr ++] = 0x80;
	if (ptr > 112) {
		memset(buf + ptr, 0, 128 - ptr);
		sha2big_round(buf, val);
		memset(buf, 0, 112);
	} else {
		memset(buf + ptr, 0, 112 - ptr);
	}
	br_enc64be(buf + 112, cc->count >> 61);
	br_enc64be(buf + 120, cc->count << 3);
	sha2big_round(buf, val);
	br_range_enc64be(dst, val, num);
}

/* see bearssl.h */
void
br_sha384_init(br_sha384_context *cc)
{
	cc->vtable = &br_sha384_vtable;
	memcpy(cc->val, IV384, sizeof IV384);
	cc->count = 0;
}

/* see bearssl.h */
void
br_sha384_update(br_sha384_context *cc, const void *data, size_t len)
{
	sha2big_update(cc, data, len);
}

/* see bearssl.h */
void
br_sha384_out(const br_sha384_context *cc, void *dst)
{
	sha2big_out(cc, dst, 6);
}

/* see bearssl.h */
uint64_t
br_sha384_state(const br_sha384_context *cc, void *dst)
{
	br_range_enc64be(dst, cc->val, 8);
	return cc->count;
}

/* see bearssl.h */
void
br_sha384_set_state(br_sha384_context *cc, const void *stb, uint64_t count)
{
	br_range_dec64be(cc->val, 8, stb);
	cc->count = count;
}

/* see bearssl.h */
void
br_sha512_init(br_sha512_context *cc)
{
	cc->vtable = &br_sha512_vtable;
	memcpy(cc->val, IV512, sizeof IV512);
	cc->count = 0;
}

/* see bearssl.h */
void
br_sha512_out(const br_sha512_context *cc, void *dst)
{
	sha2big_out(cc, dst, 8);
}

/* see bearssl.h */
const br_hash_class br_sha384_vtable = {
	sizeof(br_sha384_context),
	BR_HASHDESC_ID(br_sha384_ID)
		| BR_HASHDESC_OUT(48)
		| BR_HASHDESC_STATE(64)
		| BR_HASHDESC_LBLEN(7)
		| BR_HASHDESC_MD_PADDING
		| BR_HASHDESC_MD_PADDING_BE
		| BR_HASHDESC_MD_PADDING_128,
	(void (*)(const br_hash_class **))&br_sha384_init,
	(void (*)(const br_hash_class **, const void *, size_t))
		&br_sha384_update,
	(void (*)(const br_hash_class *const *, void *))&br_sha384_out,
	(uint64_t (*)(const br_hash_class *const *, void *))&br_sha384_state,
	(void (*)(const br_hash_class **, const void *, uint64_t))
		&br_sha384_set_state
};

/* see bearssl.h */
const br_hash_class br_sha512_vtable = {
	sizeof(br_sha512_context),
	BR_HASHDESC_ID(br_sha512_ID)
		| BR_HASHDESC_OUT(64)
		| BR_HASHDESC_STATE(64)
		| BR_HASHDESC_LBLEN(7)
		| BR_HASHDESC_MD_PADDING
		| BR_HASHDESC_MD_PADDING_BE
		| BR_HASHDESC_MD_PADDING_128,
	(void (*)(const br_hash_class **))&br_sha512_init,
	(void (*)(const br_hash_class **, const void *, size_t))
		&br_sha512_update,
	(void (*)(const br_hash_class *const *, void *))&br_sha512_out,
	(uint64_t (*)(const br_hash_class *const *, void *))&br_sha512_state,
	(void (*)(const br_hash_class **, const void *, uint64_t))
		&br_sha512_set_state
};
