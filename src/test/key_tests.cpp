#include <boost/test/unit_test.hpp>

#include <string>
#include <vector>

#include "key.h"
#include "base58.h"
#include "uint256.h"
#include "util.h"

using namespace std;

static const string strSecret1     ("5xqQTZeYeD4MExSYBUik1WfKU1YWj5yy2TJuSj3DYsPUPGpZhfg");
static const string strSecret2     ("5z4xBNprnRXbieu3WdY5Zd1CLery5QcBB9Q4tn2ttbPypeArroT");
static const string strSecret1C    ("NuSeYF6ifEDnLbhidFMEqFv8WDQ6CkzSHR82UYYnPfQBs6cZhEYW");
static const string strSecret2C    ("NztSYoLEjVG4ErGi5nGB8yus3k7YWTCFun4pBXmN2ipRo9tUeBPD");
static const CBitcoinAddress addr1 ("9T1uXXRyGgq1Q45xnxYx1iK9MpVKHvSWsF");
static const CBitcoinAddress addr2 ("9Hr2mQ31ZDM5MJ6cfYMiGz5ndMNpT86CxN");
static const CBitcoinAddress addr1C("9RZNYyqe9zSr1s5dnv7Rz653Sca6QQeF4H");
static const CBitcoinAddress addr2C("9FBniTw7Coo3LwxFpoZ5xrRRGTc1mtwaGv");


static const string strAddressBad("1HV9Lc3sNHZxwj4Zk6fB38tEmBryq2cBiF");


#ifdef KEY_TESTS_DUMPINFO
void dumpKeyInfo(uint256 privkey)
{
    CSecret secret;
    secret.resize(32);
    memcpy(&secret[0], &privkey, 32);
    vector<unsigned char> sec;
    sec.resize(32);
    memcpy(&sec[0], &secret[0], 32);
    printf("  * secret (hex): %s\n", HexStr(sec).c_str());

    for (int nCompressed=0; nCompressed<2; nCompressed++)
    {
        bool fCompressed = nCompressed == 1;
        printf("  * %s:\n", fCompressed ? "compressed" : "uncompressed");
        CBitcoinSecret bsecret;
        bsecret.SetSecret(secret, fCompressed);
        printf("    * secret (base58): %s\n", bsecret.ToString().c_str());
        CKey key;
        key.SetSecret(secret, fCompressed);
        vector<unsigned char> vchPubKey = key.GetPubKey();
        printf("    * pubkey (hex): %s\n", HexStr(vchPubKey).c_str());
        printf("    * address (base58): %s\n", CBitcoinAddress(vchPubKey).ToString().c_str());
    }
}
#endif


BOOST_AUTO_TEST_SUITE(key_tests)

BOOST_AUTO_TEST_CASE(key_test1)
{
    CBitcoinSecret bsecret1, bsecret2, bsecret1C, bsecret2C, baddress1;
    BOOST_CHECK( bsecret1.SetString (strSecret1));
    BOOST_CHECK( bsecret2.SetString (strSecret2));
    BOOST_CHECK( bsecret1C.SetString(strSecret1C));
    BOOST_CHECK( bsecret2C.SetString(strSecret2C));
    BOOST_CHECK(!baddress1.SetString(strAddressBad));

    bool fCompressed;
    CSecret secret1  = bsecret1.GetSecret (fCompressed);
    BOOST_CHECK(fCompressed == false);
    CSecret secret2  = bsecret2.GetSecret (fCompressed);
    BOOST_CHECK(fCompressed == false);
    CSecret secret1C = bsecret1C.GetSecret(fCompressed);
    BOOST_CHECK(fCompressed == true);
    CSecret secret2C = bsecret2C.GetSecret(fCompressed);
    BOOST_CHECK(fCompressed == true);

    BOOST_CHECK(secret1 == secret1C);
    BOOST_CHECK(secret2 == secret2C);

    CKey key1, key2, key1C, key2C;
    key1.SetSecret(secret1, false);
    key2.SetSecret(secret2, false);
    key1C.SetSecret(secret1, true);
    key2C.SetSecret(secret2, true);

    BOOST_CHECK(addr1.Get()  == CTxDestination(key1.GetPubKey().GetID()));
    BOOST_CHECK(addr2.Get()  == CTxDestination(key2.GetPubKey().GetID()));
    BOOST_CHECK(addr1C.Get() == CTxDestination(key1C.GetPubKey().GetID()));
    BOOST_CHECK(addr2C.Get() == CTxDestination(key2C.GetPubKey().GetID()));

    for (int n=0; n<16; n++)
    {
        string strMsg = strprintf("Very secret message %i: 11", n);
        uint256 hashMsg = Hash(strMsg.begin(), strMsg.end());

        // normal signatures

        vector<unsigned char> sign1, sign2, sign1C, sign2C;

        BOOST_CHECK(key1.Sign (hashMsg, sign1));
        BOOST_CHECK(key2.Sign (hashMsg, sign2));
        BOOST_CHECK(key1C.Sign(hashMsg, sign1C));
        BOOST_CHECK(key2C.Sign(hashMsg, sign2C));

        BOOST_CHECK( key1.Verify(hashMsg, sign1));
        BOOST_CHECK(!key1.Verify(hashMsg, sign2));
        BOOST_CHECK( key1.Verify(hashMsg, sign1C));
        BOOST_CHECK(!key1.Verify(hashMsg, sign2C));

        BOOST_CHECK(!key2.Verify(hashMsg, sign1));
        BOOST_CHECK( key2.Verify(hashMsg, sign2));
        BOOST_CHECK(!key2.Verify(hashMsg, sign1C));
        BOOST_CHECK( key2.Verify(hashMsg, sign2C));

        BOOST_CHECK( key1C.Verify(hashMsg, sign1));
        BOOST_CHECK(!key1C.Verify(hashMsg, sign2));
        BOOST_CHECK( key1C.Verify(hashMsg, sign1C));
        BOOST_CHECK(!key1C.Verify(hashMsg, sign2C));

        BOOST_CHECK(!key2C.Verify(hashMsg, sign1));
        BOOST_CHECK( key2C.Verify(hashMsg, sign2));
        BOOST_CHECK(!key2C.Verify(hashMsg, sign1C));
        BOOST_CHECK( key2C.Verify(hashMsg, sign2C));

        // compact signatures (with key recovery)

        vector<unsigned char> csign1, csign2, csign1C, csign2C;

        BOOST_CHECK(key1.SignCompact (hashMsg, csign1));
        BOOST_CHECK(key2.SignCompact (hashMsg, csign2));
        BOOST_CHECK(key1C.SignCompact(hashMsg, csign1C));
        BOOST_CHECK(key2C.SignCompact(hashMsg, csign2C));

        CKey rkey1, rkey2, rkey1C, rkey2C;

        BOOST_CHECK(rkey1.SetCompactSignature (hashMsg, csign1));
        BOOST_CHECK(rkey2.SetCompactSignature (hashMsg, csign2));
        BOOST_CHECK(rkey1C.SetCompactSignature(hashMsg, csign1C));
        BOOST_CHECK(rkey2C.SetCompactSignature(hashMsg, csign2C));


        BOOST_CHECK(rkey1.GetPubKey()  == key1.GetPubKey());
        BOOST_CHECK(rkey2.GetPubKey()  == key2.GetPubKey());
        BOOST_CHECK(rkey1C.GetPubKey() == key1C.GetPubKey());
        BOOST_CHECK(rkey2C.GetPubKey() == key2C.GetPubKey());
    }
}

static bool SplitDerSignature(const vector<unsigned char>& sig, vector<unsigned char>& r, vector<unsigned char>& s)
{
    if (sig.size() < 8 || sig[0] != 0x30 || (sig[1] & 0x80))
        return false;
    size_t pos = 2;
    if (sig[pos++] != 0x02)
        return false;
    size_t rlen = sig[pos++];
    if (pos + rlen > sig.size())
        return false;
    r.assign(sig.begin() + pos, sig.begin() + pos + rlen);
    pos += rlen;
    if (pos >= sig.size() || sig[pos++] != 0x02)
        return false;
    size_t slen = sig[pos++];
    if (pos + slen > sig.size())
        return false;
    s.assign(sig.begin() + pos, sig.begin() + pos + slen);
    return true;
}

static vector<unsigned char> EncodeDer(const vector<unsigned char>& r, const vector<unsigned char>& s)
{
    vector<unsigned char> body;
    body.push_back(0x02);
    body.push_back(static_cast<unsigned char>(r.size()));
    body.insert(body.end(), r.begin(), r.end());
    body.push_back(0x02);
    body.push_back(static_cast<unsigned char>(s.size()));
    body.insert(body.end(), s.begin(), s.end());

    vector<unsigned char> out;
    out.push_back(0x30);
    out.push_back(static_cast<unsigned char>(body.size()));
    out.insert(out.end(), body.begin(), body.end());
    return out;
}

// OpenSSL 1.0.0p and later reject these encodings. Nodes built before that accepted them.
BOOST_AUTO_TEST_CASE(key_lax_der)
{
    CKey key;
    key.MakeNewKey(false);

    string strMsg = "lax der signature";
    uint256 hashMsg = Hash(strMsg.begin(), strMsg.end());
    vector<unsigned char> sign;
    BOOST_CHECK(key.Sign(hashMsg, sign));
    BOOST_CHECK(key.Verify(hashMsg, sign));

    vector<unsigned char> r, s;
    BOOST_CHECK(SplitDerSignature(sign, r, s));

    vector<unsigned char> rPadded(1, 0x00);
    rPadded.insert(rPadded.end(), r.begin(), r.end());
    BOOST_CHECK(key.Verify(hashMsg, EncodeDer(rPadded, s)));

    vector<unsigned char> body(sign.begin() + 2, sign.end());
    vector<unsigned char> longForm;
    longForm.push_back(0x30);
    longForm.push_back(0x81);
    longForm.push_back(static_cast<unsigned char>(body.size()));
    longForm.insert(longForm.end(), body.begin(), body.end());
    BOOST_CHECK(key.Verify(hashMsg, longForm));

    vector<unsigned char> trailing = sign;
    trailing.push_back(0x00);
    BOOST_CHECK(key.Verify(hashMsg, trailing));

    vector<unsigned char> empty;
    BOOST_CHECK(!key.Verify(hashMsg, empty));
    vector<unsigned char> garbage(3, 0x00);
    BOOST_CHECK(!key.Verify(hashMsg, garbage));
}

BOOST_AUTO_TEST_SUITE_END()
