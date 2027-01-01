#include "../detail/ManapiUtils.hpp"
#include <manapicore/num/ManapiBigint.hpp>

#if MANAPICORE_GMP_DEPENDENCY

#include <cmath>
#include <algorithm>
#include <memory.h>
#include <codecvt>

/* gmp's inline functions (e.g. mpz_sizeinbase) contain int -> size_t
 * conversions that trigger -Wsign-conversion inside the system header:
 * nothing to fix on our side */
#if defined(__GNUC__)
#   pragma GCC diagnostic push
#   pragma GCC diagnostic ignored "-Wsign-conversion"
#endif
#include <gmp.h>
#if defined(__GNUC__)
#   pragma GCC diagnostic pop
#endif

#include <manapicore/ManapiErrors.hpp>
#include <manapicore/json/ManapiJson.hpp>
#include <manapicore/ManapiTime.hpp>
#include <manapicore/log/ManapiDebug.hpp>

struct manapi::bigint::data_t {
    mpf_t m;
};

static void mpz_set_sll(mpz_t n, long long sll)
{
    mpz_set_si(n, (int)(sll >> 32));     /* n = (int)sll >> 32 */
    mpz_mul_2exp(n, n, 32 );             /* n <<= 32 */
    mpz_add_ui(n, n, (unsigned int)sll); /* n += (unsigned int)sll */
}

[[maybe_unused]] static void mpz_set_ull(mpz_t n, unsigned long long ull)
{
    mpz_set_ui(n, (unsigned int)(ull >> 32)); /* n = (unsigned int)(ull >> 32) */
    mpz_mul_2exp(n, n, 32);                   /* n <<= 32 */
    mpz_add_ui(n, n, (unsigned int)ull);      /* n += (unsigned int)ull */
}

static uint64_t mpz_get_ull(mpz_t n)
{
    unsigned long long lo, hi;
    mpz_t tmp;

    mpz_init( tmp );
    mpz_mod_2exp( tmp, n, 64 );   /* tmp = (lower 64 bits of n) */

    lo = mpz_get_ui( tmp );       /* lo = tmp & 0xffffffff */ 
    mpz_div_2exp( tmp, tmp, 32 ); /* tmp >>= 32 */
    hi = mpz_get_ui( tmp );       /* hi = tmp & 0xffffffff */

    mpz_clear( tmp );

    return (((uint64_t)hi) << 32) + lo;
}

[[maybe_unused]] static int64_t mpz_get_sll(mpz_t n) {
    return (int64_t)mpz_get_ull(n); /* just use unsigned version */
}

static manapi::bigint::data_t * bigint__new ( uint32_t precision ) {
    auto const x = new manapi::bigint::data_t{};
    mpf_init2(x->m, precision);
    return x;
}

void manapi::bigint::data_t_deleter::operator()(data_t *n) MANAPICORE_NOEXCEPT {
    if (n) {
        mpf_clear(n->m);
        delete n;
    }
}

manapi::bigint::bigint(uint32_t precision) {
    this->x.reset(::bigint__new(precision));
    this->parse(static_cast<int64_t>(0));
}

manapi::bigint::bigint(int64_t num, uint32_t precision) {
    this->x.reset(::bigint__new(precision));
    this->parse(num);
}

manapi::bigint::bigint(int num, uint32_t precision) {
    this->x.reset(::bigint__new(precision));
    this->parse(static_cast<int64_t> (num));
}

manapi::bigint::bigint(double num, uint32_t precision) {
    this->x.reset(::bigint__new(precision));
    this->parse(num);
}

manapi::bigint::bigint(long double num, uint32_t precision)  {
    this->x.reset(::bigint__new(precision));
    this->parse(num);
}

manapi::bigint::bigint(std::string_view num, uint32_t precision) {
    this->x.reset(::bigint__new(precision));
    this->parse(num);
}

// manapi::bigint::bigint(mpf_ptr num, uint32_t precision) {
//     mpf_set (*x, num);
//     precision(precision);
// }

manapi::bigint::bigint(bigint &&other) MANAPICORE_NOEXCEPT {
    this->x = std::move(other.x);
}

manapi::bigint &manapi::bigint::operator=(bigint &&other) MANAPICORE_NOEXCEPT {
    this->x = std::move(other.x);
    return *this;
}

manapi::bigint::bigint(const manapi::bigint &other) {
    this->x.reset(::bigint__new(other.precision()));
    *this = other;
}

manapi::bigint::~bigint() = default;

// parse

int manapi::bigint::parse(std::string_view num) {
    if (mpf_set_str (this->x->m, num.data(), 10))
        return ERR_INVALID_ARGUMENT;
    return ERR_OK;
}

void manapi::bigint::parse(int64_t num) {
    //mpf_set_si (this->x->m, num);
    
    mpz_t temp_z;
    mpz_init (temp_z);
    mpz_set_sll(temp_z, num);

    mpf_set_z(this->x->m, temp_z);

    mpz_clear(temp_z);
}

void manapi::bigint::parse(double num) {
    mpf_set_d (this->x->m, num);
}

void manapi::bigint::parse(long double num) {
    mpf_set_d (this->x->m, static_cast <double> (num));
}

std::string manapi::bigint::to_string() const {
    mp_exp_t exponent;
    char buf[4096];
    mpf_get_str (buf, &exponent, 10, sizeof (buf) - 2, this->x->m);
    std::string ret(buf);

    if (!ret.empty()) {
        // BUG-004 fixed: handle negative exponent and leading zero for negatives
        bool neg = false;
        if (ret[0] == '-') {
            neg = true;
            ret.erase(0, 1);
        }
        if (exponent < 0) {
            ret.insert(0, "0.");
            ret.append(static_cast<std::size_t>(-exponent) - 1, '0');
        }
        else if (ret.size() > static_cast<std::size_t>(exponent)) {
            ret.insert(static_cast<std::size_t>(exponent), exponent == 0 ? "0." : ".");
        }
        else {
            ret.append(static_cast<std::size_t>(exponent) - ret.size(), '0');
        }
        if (neg) {
            ret.insert(0, "-");
        }
        return ret;
    }

    return "0";
}

int64_t manapi::bigint::to_int64() const {
    return mpf_get_si(this->x->m);
}

double manapi::bigint::to_double() const {
    return mpf_get_d(this->x->m);
}

manapi::bigint manapi::bigint::operator+(const manapi::bigint &oth) const {
    bigint n (*this);

    mpf_add (n.x->m, n.x->m, oth.x->m);

    return std::move(n);
}

manapi::bigint manapi::bigint::operator+(int64_t oth) const {
    bigint n(*this);

    mpz_t temp_z;
    mpz_init (temp_z);
    mpz_set_sll(temp_z, oth);

    mpf_t temp_f;
    mpf_init(temp_f);
    mpf_set_z(temp_f, temp_z);

    mpf_add(n.x->m, n.x->m, temp_f);

    mpf_clear(temp_f);
    mpz_clear(temp_z);

    return std::move(n);
}

manapi::bigint manapi::bigint::operator+(int oth) const {
    return std::move(this->operator+(static_cast<int64_t> (oth)));
}

manapi::bigint manapi::bigint::operator/(const manapi::bigint &oth) const {
    if (oth == 0)
        throw manapi::exception(ERR_DATA_LOSS, "bigint:Divided by zero");

    bigint n;

    n.precision(static_cast<uint32_t>(mpf_get_prec (this->x->m)));

    mpf_div (n.x->m, this->x->m, oth.x->m);

    return std::move(n);
}

manapi::bigint manapi::bigint::operator/(int oth) const {
    return std::move(bigint(*this / bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)))));
}

manapi::bigint manapi::bigint::operator/(int64_t oth) const {
    return std::move(bigint(*this / bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)))));
}

manapi::bigint manapi::bigint::operator/(double oth) const {
    return std::move(bigint(*this / bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)))));
}

manapi::bigint manapi::bigint::operator/(long double oth) const {
    return std::move(bigint(*this / bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)))));
}

manapi::bigint manapi::bigint::root(uint32_t oth) const {
    // BUG-003 fixed: compute the oth root of *this (was: pow)
    bigint n;
    n.precision(static_cast<uint32_t>(mpf_get_prec(this->x->m)));
    if (oth == 0) {
        mpf_set_ui(n.x->m, 1);
    } else if (oth == 1) {
        mpf_set(n.x->m, this->x->m);
    } else if (oth == 2) {
        mpf_sqrt(n.x->m, this->x->m);
    } else {
        // GMP mpf has no n-th root; compute via double math (precision-limited)
        mpf_set_d(n.x->m, std::pow(mpf_get_d(this->x->m), 1.0 / static_cast<double>(oth)));
    }
    return n;
}

manapi::bigint manapi::bigint::sqrt(uint32_t) const {
    // BUG-003 fixed: square root of *this (was: sqrt of the argument)
    bigint n;
    n.precision(static_cast<uint32_t>(mpf_get_prec(this->x->m)));
    mpf_sqrt(n.x->m, this->x->m);
    return n;
}

manapi::bigint manapi::bigint::operator-(const manapi::bigint &oth) const {
    bigint n;

    n.precision(static_cast<uint32_t>(mpf_get_prec (this->x->m)));

    mpf_sub (n.x->m, this->x->m, oth.x->m);

    return std::move(n);
}

manapi::bigint manapi::bigint::operator-(int oth) const {
    return std::move(operator+(-oth));
}

manapi::bigint manapi::bigint::operator-(int64_t oth) const {
    // bigint n;
    //
    // n.precision(mpf_get_prec (this->x->m));
    //
    // if (oth > 0) {
    //     mpf_sub_ui (n.x->m, this->x->m, oth);
    // }
    // else {
    //     mpf_add_ui (n.x->m, this->x->m, -oth);
    // }
    // return std::move(n);

    bigint n(*this);

    mpz_t temp_z;
    mpz_init (temp_z);
    mpz_set_sll(temp_z, oth);

    mpf_t temp_f;
    mpf_init(temp_f);
    mpf_set_z(temp_f, temp_z);

    mpf_sub(n.x->m, n.x->m, temp_f);

    mpf_clear(temp_f);
    mpz_clear(temp_z);

    return std::move(n);
}

manapi::bigint manapi::bigint::operator-(double oth) const {
    return std::move(bigint(*this - bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)))));
}

manapi::bigint manapi::bigint::operator+(double oth) const {
    return std::move(bigint(*this + bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)))));
}

manapi::bigint manapi::bigint::operator-(long double oth) const {
    return std::move(bigint(*this - bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)))));
}

manapi::bigint manapi::bigint::operator+(long double oth) const {
    return std::move(bigint(*this + bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)))));
}

manapi::bigint manapi::bigint::operator*(const manapi::bigint &oth) const {
    bigint n;

    n.precision(static_cast<uint32_t>(mpf_get_prec (this->x->m)));

    mpf_mul (n.x->m, this->x->m, oth.x->m);

    return std::move(n);
}

manapi::bigint manapi::bigint::operator*(int64_t oth) const {
    return std::move(bigint(*this * bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)))));
}

manapi::bigint manapi::bigint::operator*(int oth) const {
    return std::move(bigint(*this * bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)))));
}

manapi::bigint manapi::bigint::operator*(long double oth) const {
    return std::move(bigint(*this * bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)))));
}

manapi::bigint manapi::bigint::operator*(double oth) const {
    return std::move(bigint(*this * bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)))));
}

manapi::bigint& manapi::bigint::operator-=(const manapi::bigint &oth) {
    mpf_sub (this->x->m, this->x->m, oth.x->m);
    return *this;
}

manapi::bigint& manapi::bigint::operator+=(const manapi::bigint &oth) {
    mpf_add (this->x->m, this->x->m, oth.x->m);
    return *this;
}

manapi::bigint& manapi::bigint::operator-=(int64_t oth) {
    operator+=(-oth);
    return *this;
}

manapi::bigint& manapi::bigint::operator+=(int64_t oth) {
    *this = operator+(oth);
    return *this;
}

manapi::bigint& manapi::bigint::operator-=(int oth) {
    operator+=(-oth);
    return *this;
}

manapi::bigint& manapi::bigint::operator+=(int oth) {
    operator+=(static_cast<int64_t> (oth));
    return *this;
}

manapi::bigint& manapi::bigint::operator-=(double oth) {
    operator+=(-oth);
    return *this;
}

manapi::bigint& manapi::bigint::operator+=(double oth) {
    operator+=(static_cast<long double> (oth));
    return *this;
}

manapi::bigint& manapi::bigint::operator-=(long double oth) {
    operator+=(-oth);
    return *this;
}

manapi::bigint& manapi::bigint::operator+=(long double oth) {
    *this = *this + oth;
    return *this;
}

manapi::bigint& manapi::bigint::operator*=(const manapi::bigint &oth) {
    mpf_mul (this->x->m, this->x->m, oth.x->m);
    return *this;
}

manapi::bigint& manapi::bigint::operator*=(int64_t oth) {
    *this = *this * oth;
    return *this;
}

manapi::bigint& manapi::bigint::operator*=(int oth) {
    *this = *this * oth;
    return *this;
}

manapi::bigint& manapi::bigint::operator*=(double oth) {
    *this = *this * oth;
    return *this;
}

manapi::bigint& manapi::bigint::operator*=(long double oth) {
    *this = *this * oth;
    return *this;
}

manapi::bigint& manapi::bigint::operator/=(int64_t oth) {
    *this = *this / oth;
    return *this;
}

manapi::bigint& manapi::bigint::operator/=(int oth) {
    *this = *this / oth;
    return *this;
}

manapi::bigint& manapi::bigint::operator/=(double oth) {
    *this = *this / oth;
    return *this;
}

manapi::bigint& manapi::bigint::operator/=(long double oth) {
    *this = *this / oth;
    return *this;
}

manapi::bigint& manapi::bigint::operator/=(const manapi::bigint &oth) {
    mpf_div (this->x->m, this->x->m, oth.x->m);
    return *this;
}

bool manapi::bigint::operator==(const manapi::bigint &oth) const {
    return mpf_cmp (this->x->m, oth.x->m) == 0;
}

bool manapi::bigint::operator==(int64_t oth) const {
    return *this == bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator==(double oth) const {
    return *this == bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator==(int oth) const {
    return *this == bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator==(std::string_view oth) const {
    return *this == bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator!=(const manapi::bigint &oth) const {
    return mpf_cmp (this->x->m, oth.x->m) != 0;   // BUG-001 fixed
}

bool manapi::bigint::operator!=(int64_t oth) const {
    return *this != bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator!=(double oth) const {
    return *this != bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator!=(int oth) const {
    return *this != bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator!=(std::string_view oth) const {
    return *this != bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator>(const manapi::bigint &oth) const {
    return mpf_cmp (this->x->m, oth.x->m) > 0;    // BUG-001 fixed
}

bool manapi::bigint::operator>(int64_t oth) const {
    return *this > bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator>(double oth) const {
    return *this > bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator>(int oth) const {
    return *this > bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator>(std::string_view oth) const {
    return *this > bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator<(const manapi::bigint &oth) const {
    return mpf_cmp (this->x->m, oth.x->m) < 0;
}

bool manapi::bigint::operator<(int64_t oth) const {
    return *this < bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator<(double oth) const {
    return *this < bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator<(int oth) const {
    return *this < bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator<(std::string_view oth) const {
    return *this < bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator>=(const manapi::bigint &oth) const {
    return *this == oth || *this > oth;
}

bool manapi::bigint::operator>=(int64_t oth) const {
    return *this >= bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator>=(double oth) const {
    return *this >= bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator>=(int oth) const {
    return *this >= bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator>=(std::string_view oth) const {
    return *this >= bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator<=(const manapi::bigint &oth) const {
    return *this == oth || *this < oth;
}

bool manapi::bigint::operator<=(int64_t oth) const {
    return *this <= bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator<=(double oth) const {
    return *this <= bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator<=(int oth) const {
    return *this <= bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

bool manapi::bigint::operator<=(std::string_view oth) const {
    return *this <= bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

manapi::bigint &manapi::bigint::operator--() {
    mpf_sub_ui (this->x->m, this->x->m, 1);
    return *this;
}

manapi::bigint &manapi::bigint::operator++() {
    mpf_add_ui (this->x->m, this->x->m, 1);
    return *this;
}

manapi::bigint manapi::bigint::operator!() const {
    bigint copy (*this);

    mpf_neg (copy.x->m, copy.x->m);

    return std::move(copy);
}

manapi::bigint manapi::bigint::operator-() const {
    bigint copy (*this);

    mpf_neg (copy.x->m, copy.x->m);

    return std::move(copy);
}

manapi::bigint & manapi::bigint::operator=(std::string_view oth) {
    return *this = bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

manapi::bigint& manapi::bigint::operator=(const manapi::bigint &oth) {
    if (this != &oth) {
        mpf_set_prec(this->x->m, oth.precision());
        mpf_set(this->x->m, oth.x->m);
    }

    return *this;
}

manapi::bigint & manapi::bigint::operator=(int64_t oth) {
    return *this = bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

manapi::bigint & manapi::bigint::operator=(int oth) {
    return *this = bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

manapi::bigint & manapi::bigint::operator=(double oth) {
    return *this = bigint (oth, static_cast<uint32_t>(mpf_get_prec(this->x->m)));
}

void manapi::bigint::precision(uint32_t precision) {
    mpf_set_prec (this->x->m, precision);
}

uint32_t manapi::bigint::precision() const {
    return static_cast<uint32_t>(mpf_get_prec(this->x->m));
}

// other

std::ostream &operator<<(std::ostream &os, const manapi::bigint &m) {
    return os << m.to_string();
}

std::istream &operator>>(std::istream &is, manapi::bigint &m) {
    std::string result;
    is >> result;

    m.parse(result);

    return is;
}

#endif