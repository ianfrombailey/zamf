// gnustl (gcc 4.6) config/locale/generic monetary_members.cc and numeric_members.cc: the "C" locale data of
// moneypunct and numpunct.
#include "rt_facets.h"

namespace zamf_rt {

// 003fec18, 003fec14
const char* __num_base::_S_atoms_out = "-+xX0123456789abcdef0123456789ABCDEF";
const char* __num_base::_S_atoms_in = "-+xX0123456789abcdefABCDEF";
// 003d0500: symbol, sign, none, value
const money_base::pattern money_base::_S_default_pattern = {{symbol, sign, none, value}};
// 003fec1c
const char* money_base::_S_atoms = "-0123456789";

// monetary_members.cc

// 00334154
template <> void moneypunct<char, true>::_M_initialize_moneypunct(__c_locale, const char*)
{
    // "C" locale.
    if (!_M_data)
        _M_data = new __moneypunct_cache<char, true>;

    _M_data->_M_decimal_point = '.';
    _M_data->_M_thousands_sep = ',';
    _M_data->_M_grouping = "";
    _M_data->_M_grouping_size = 0;
    _M_data->_M_curr_symbol = "";
    _M_data->_M_curr_symbol_size = 0;
    _M_data->_M_positive_sign = "";
    _M_data->_M_positive_sign_size = 0;
    _M_data->_M_negative_sign = "";
    _M_data->_M_negative_sign_size = 0;
    _M_data->_M_frac_digits = 0;
    _M_data->_M_pos_format = money_base::_S_default_pattern;
    _M_data->_M_neg_format = money_base::_S_default_pattern;

    for (size_t i = 0; i < money_base::_S_end; ++i)
        _M_data->_M_atoms[i] = money_base::_S_atoms[i];
}

// 003342a0
template <> void moneypunct<char, false>::_M_initialize_moneypunct(__c_locale, const char*)
{
    // "C" locale.
    if (!_M_data)
        _M_data = new __moneypunct_cache<char, false>;

    _M_data->_M_decimal_point = '.';
    _M_data->_M_thousands_sep = ',';
    _M_data->_M_grouping = "";
    _M_data->_M_grouping_size = 0;
    _M_data->_M_curr_symbol = "";
    _M_data->_M_curr_symbol_size = 0;
    _M_data->_M_positive_sign = "";
    _M_data->_M_positive_sign_size = 0;
    _M_data->_M_negative_sign = "";
    _M_data->_M_negative_sign_size = 0;
    _M_data->_M_frac_digits = 0;
    _M_data->_M_pos_format = money_base::_S_default_pattern;
    _M_data->_M_neg_format = money_base::_S_default_pattern;

    for (size_t i = 0; i < money_base::_S_end; ++i)
        _M_data->_M_atoms[i] = money_base::_S_atoms[i];
}

// 003343ec (landing pad 0033442c)
template <> moneypunct<char, true>::~moneypunct()
{
    delete _M_data;
}

// 00334458 (landing pad 00334498)
template <> moneypunct<char, false>::~moneypunct()
{
    delete _M_data;
}

// 003344c4
template <> void moneypunct<wchar_t, true>::_M_initialize_moneypunct(__c_locale, const char*)
{
    // "C" locale.
    if (!_M_data)
        _M_data = new __moneypunct_cache<wchar_t, true>;

    _M_data->_M_decimal_point = L'.';
    _M_data->_M_thousands_sep = L',';
    _M_data->_M_grouping = "";
    _M_data->_M_grouping_size = 0;
    _M_data->_M_curr_symbol = L"";
    _M_data->_M_curr_symbol_size = 0;
    _M_data->_M_positive_sign = L"";
    _M_data->_M_positive_sign_size = 0;
    _M_data->_M_negative_sign = L"";
    _M_data->_M_negative_sign_size = 0;
    _M_data->_M_frac_digits = 0;
    _M_data->_M_pos_format = money_base::_S_default_pattern;
    _M_data->_M_neg_format = money_base::_S_default_pattern;

    for (size_t i = 0; i < money_base::_S_end; ++i)
        _M_data->_M_atoms[i] = static_cast<wchar_t>((unsigned char)money_base::_S_atoms[i]);
}

// 00334614
template <> void moneypunct<wchar_t, false>::_M_initialize_moneypunct(__c_locale, const char*)
{
    // "C" locale.
    if (!_M_data)
        _M_data = new __moneypunct_cache<wchar_t, false>;

    _M_data->_M_decimal_point = L'.';
    _M_data->_M_thousands_sep = L',';
    _M_data->_M_grouping = "";
    _M_data->_M_grouping_size = 0;
    _M_data->_M_curr_symbol = L"";
    _M_data->_M_curr_symbol_size = 0;
    _M_data->_M_positive_sign = L"";
    _M_data->_M_positive_sign_size = 0;
    _M_data->_M_negative_sign = L"";
    _M_data->_M_negative_sign_size = 0;
    _M_data->_M_frac_digits = 0;
    _M_data->_M_pos_format = money_base::_S_default_pattern;
    _M_data->_M_neg_format = money_base::_S_default_pattern;

    for (size_t i = 0; i < money_base::_S_end; ++i)
        _M_data->_M_atoms[i] = static_cast<wchar_t>((unsigned char)money_base::_S_atoms[i]);
}

// 00334764 (landing pad 003347a4)
template <> moneypunct<wchar_t, true>::~moneypunct()
{
    delete _M_data;
}

// 003347d0 (landing pad 00334810)
template <> moneypunct<wchar_t, false>::~moneypunct()
{
    delete _M_data;
}

// numeric_members.cc

// 0033483c
template <> void numpunct<char>::_M_initialize_numpunct(__c_locale)
{
    // "C" locale.
    if (!_M_data)
        _M_data = new __numpunct_cache<char>;

    _M_data->_M_grouping = "";
    _M_data->_M_grouping_size = 0;
    _M_data->_M_use_grouping = false;

    _M_data->_M_decimal_point = '.';
    _M_data->_M_thousands_sep = ',';

    for (size_t i = 0; i < __num_base::_S_oend; ++i)
        _M_data->_M_atoms_out[i] = __num_base::_S_atoms_out[i];

    for (size_t j = 0; j < __num_base::_S_iend; ++j)
        _M_data->_M_atoms_in[j] = __num_base::_S_atoms_in[j];

    _M_data->_M_truename = "true";
    _M_data->_M_truename_size = 4;
    _M_data->_M_falsename = "false";
    _M_data->_M_falsename_size = 5;
}

// 00334974 (landing pad 003349b4)
template <> numpunct<char>::~numpunct()
{
    delete _M_data;
}

// 003349e0
template <> void numpunct<wchar_t>::_M_initialize_numpunct(__c_locale)
{
    // "C" locale.
    if (!_M_data)
        _M_data = new __numpunct_cache<wchar_t>;

    _M_data->_M_grouping = "";
    _M_data->_M_grouping_size = 0;
    _M_data->_M_use_grouping = false;

    _M_data->_M_decimal_point = L'.';
    _M_data->_M_thousands_sep = L',';

    // use ctype::widen code without the facet.
    for (size_t i = 0; i < __num_base::_S_oend; ++i)
        _M_data->_M_atoms_out[i] = static_cast<wchar_t>((unsigned char)__num_base::_S_atoms_out[i]);

    for (size_t j = 0; j < __num_base::_S_iend; ++j)
        _M_data->_M_atoms_in[j] = static_cast<wchar_t>((unsigned char)__num_base::_S_atoms_in[j]);

    _M_data->_M_truename = L"true";
    _M_data->_M_truename_size = 4;
    _M_data->_M_falsename = L"false";
    _M_data->_M_falsename_size = 5;
}

// 00334b08 (landing pad 00334b48)
template <> numpunct<wchar_t>::~numpunct()
{
    delete _M_data;
}

} // namespace zamf_rt
