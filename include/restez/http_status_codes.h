//
// Created by luc on 2026-11-16.
//

#ifndef RESTEZ_HTTP_STATUSCODES_H
#define RESTEZ_HTTP_STATUSCODES_H
#include <cstdint>
#include <string_view>

namespace restez {
enum class HttpStatusCodes : std::uint16_t {
  // Informational (100–199)
  CONTINUE = 100,
  SWITCHING_PROTOCOLS = 101,
  PROCESSING [[deprecated]] = 102,
  EARLY_HINTS = 103,

  // Successful (200–299)
  OK = 200,
  CREATED = 201,
  ACCEPTED = 202,
  NON_AUTHORITATIVE_INFORMATION = 203,
  NO_CONTENT = 204,
  RESET_CONTENT = 205,
  PARTIAL_CONTENT = 206,
  MULTI_STATUS = 207,
  ALREADY_REPORTED = 208,
  IM_USED = 226,

  // Redirection (300–399)
  MULTIPLE_CHOICES = 300,
  MOVED_PERMANENTLY = 301,
  FOUND = 302,
  SEE_OTHER = 303,
  NOT_MODIFIED = 304,
  USE_PROXY [[deprecated]] = 305,
  UNUSED = 306,
  TEMPORARY_REDIRECT = 307,
  PERMANENT_REDIRECT = 308,

  // Client Errors (400–499)
  BAD_REQUEST = 400,
  UNAUTHORIZED = 401,
  PAYMENT_REQUIRED = 402,
  FORBIDDEN = 403,
  NOT_FOUND = 404,
  METHOD_NOT_ALLOWED = 405,
  NOT_ACCEPTABLE = 406,
  PROXY_AUTHENTICATION_REQUIRED = 407,
  REQUEST_TIMEOUT = 408,
  CONFLICT = 409,
  GONE = 410,
  LENGTH_REQUIRED = 411,
  PRECONDITION_FAILED = 412,
  CONTENT_TOO_LARGE = 413,
  URI_TOO_LONG = 414,
  UNSUPPORTED_MEDIA_TYPE = 415,
  RANGE_NOT_SATISFIABLE = 416,
  EXPECTATION_FAILED = 417,
  IM_A_TEAPOT = 418,
  MISDIRECTED_REQUEST = 421,
  UNPROCESSABLE_CONTENT = 422,
  LOCKED = 423,
  FAILED_DEPENDENCY = 424,
  TOO_EARLY = 425,
  UPGRADE_REQUIRED = 426,
  PRECONDITION_REQUIRED = 428,
  TOO_MANY_REQUESTS = 429,
  REQUEST_HEADER_FIELDS_TOO_LARGE = 431,
  UNAVAILABLE_FOR_LEGAL_REASONS = 451,

  // Server Errors (500–599)
  INTERNAL_SERVER_ERROR = 500,
  NOT_IMPLEMENTED = 501,
  BAD_GATEWAY = 502,
  SERVICE_UNAVAILABLE = 503,
  GATEWAY_TIMEOUT = 504,
  HTTP_VERSION_NOT_SUPPORTED = 505,
  VARIANT_ALSO_NEGOTIATES = 506,
  INSUFFICIENT_STORAGE = 507,
  LOOP_DETECTED = 508,
  NOT_EXTENDED = 510,
  NETWORK_AUTHENTICATION_REQUIRED = 511
};

constexpr std::string_view toStatusText(const HttpStatusCodes status) noexcept {
    using enum HttpStatusCodes;

    switch (status) {
        // Informational (100–199)
        case CONTINUE:                        return "Continue";
        case SWITCHING_PROTOCOLS:             return "Switching Protocols";
        #pragma GCC diagnostic push
        #pragma GCC diagnostic ignored "-Wdeprecated-declarations"
        case PROCESSING:                      return "Processing";
        #pragma GCC diagnostic pop
        case EARLY_HINTS:                     return "Early Hints";

        // Successful (200–299)
        case OK:                              return "OK";
        case CREATED:                         return "Created";
        case ACCEPTED:                        return "Accepted";
        case NON_AUTHORITATIVE_INFORMATION:   return "Non-Authoritative Information";
        case NO_CONTENT:                      return "No Content";
        case RESET_CONTENT:                   return "Reset Content";
        case PARTIAL_CONTENT:                 return "Partial Content";
        case MULTI_STATUS:                    return "Multi-Status";
        case ALREADY_REPORTED:                return "Already Reported";
        case IM_USED:                         return "IM Used";

        // Redirection (300–399)
        case MULTIPLE_CHOICES:                return "Multiple Choices";
        case MOVED_PERMANENTLY:               return "Moved Permanently";
        case FOUND:                           return "Found";
        case SEE_OTHER:                       return "See Other";
        case NOT_MODIFIED:                    return "Not Modified";
        #pragma GCC diagnostic push
        #pragma GCC diagnostic ignored "-Wdeprecated-declarations"
        case USE_PROXY:                       return "Use Proxy";
        #pragma GCC diagnostic pop
        case UNUSED:                          return "unused";
        case TEMPORARY_REDIRECT:              return "Temporary Redirect";
        case PERMANENT_REDIRECT:              return "Permanent Redirect";

        // Client Errors (400–499)
        case BAD_REQUEST:                     return "Bad Request";
        case UNAUTHORIZED:                    return "Unauthorized";
        case PAYMENT_REQUIRED:                return "Payment Required";
        case FORBIDDEN:                       return "Forbidden";
        case NOT_FOUND:                       return "Not Found";
        case METHOD_NOT_ALLOWED:              return "Method Not Allowed";
        case NOT_ACCEPTABLE:                  return "Not Acceptable";
        case PROXY_AUTHENTICATION_REQUIRED:   return "Proxy Authentication Required";
        case REQUEST_TIMEOUT:                 return "Request Timeout";
        case CONFLICT:                        return "Conflict";
        case GONE:                            return "Gone";
        case LENGTH_REQUIRED:                 return "Length Required";
        case PRECONDITION_FAILED:             return "Precondition Failed";
        case CONTENT_TOO_LARGE:               return "Content Too Large";
        case URI_TOO_LONG:                    return "URI Too Long";
        case UNSUPPORTED_MEDIA_TYPE:          return "Unsupported Media Type";
        case RANGE_NOT_SATISFIABLE:           return "Range Not Satisfiable";
        case EXPECTATION_FAILED:              return "Expectation Failed";
        case IM_A_TEAPOT:                     return "I'm a teapot";
        case MISDIRECTED_REQUEST:             return "Misdirected Request";
        case UNPROCESSABLE_CONTENT:           return "Unprocessable Content";
        case LOCKED:                          return "Locked";
        case FAILED_DEPENDENCY:               return "Failed Dependency";
        case TOO_EARLY:                       return "Too Early";
        case UPGRADE_REQUIRED:                return "Upgrade Required";
        case PRECONDITION_REQUIRED:           return "Precondition Required";
        case TOO_MANY_REQUESTS:               return "Too Many Requests";
        case REQUEST_HEADER_FIELDS_TOO_LARGE: return "Request Header Fields Too Large";
        case UNAVAILABLE_FOR_LEGAL_REASONS:   return "Unavailable For Legal Reasons";

        // Server Errors (500–599)
        case INTERNAL_SERVER_ERROR:           return "Internal Server Error";
        case NOT_IMPLEMENTED:                 return "Not Implemented";
        case BAD_GATEWAY:                     return "Bad Gateway";
        case SERVICE_UNAVAILABLE:             return "Service Unavailable";
        case GATEWAY_TIMEOUT:                 return "Gateway Timeout";
        case HTTP_VERSION_NOT_SUPPORTED:      return "HTTP Version Not Supported";
        case VARIANT_ALSO_NEGOTIATES:         return "Variant Also Negotiates";
        case INSUFFICIENT_STORAGE:            return "Insufficient Storage";
        case LOOP_DETECTED:                   return "Loop Detected";
        case NOT_EXTENDED:                    return "Not Extended";
        case NETWORK_AUTHENTICATION_REQUIRED: return "Network Authentication Required";
    }

    return "Unknown Status"; // Fallback if an invalid integer is cast to HttpStatus
}

}
#endif  // RESTEZ_HTTP_STATUSCODES_H
