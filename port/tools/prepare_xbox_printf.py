#!/usr/bin/env python3
"""Build the pinned public-domain SDK formatter with MSVCRT-compatible
null string handling, without modifying the SDK checkout."""
import hashlib
import pathlib
import sys

src = pathlib.Path(sys.argv[1]) / "lib/pdclib/functions/_PDCLIB/_PDCLIB_print.c"
data = src.read_bytes()
if hashlib.sha256(data).hexdigest() != "572bca7e4367c95d58442422acfe25d21fe3171cc4f378a66ae92c2351f09658":
    raise SystemExit("unexpected pinned PDCLib formatter source")
old = b"static void stringformat( const char * s, struct _PDCLIB_status_t * status )\n{\n"
new = old + b'    /* The original Windows engine may pass null optional strings. */\n    if ( s == NULL ) s = "(null)";\n'
if data.count(old) != 1:
    raise SystemExit("formatter anchor changed")
data = data.replace(old,new)
def once(old,new):
    global data
    if data.count(old)!=1:
        raise SystemExit("formatter patch anchor changed")
    data=data.replace(old,new)
helper=b"""
extern int port_xbox_float_body(char *,double,char,int,int,int *,int *);
static void port_floatformat(char kind, struct _PDCLIB_status_t *status)
{
 _Static_assert(sizeof(long double)==sizeof(double),"native Windows long double ABI");
 char body[1400];int negative=0,special=0;
 double value=(status->flags&E_ldouble)?(double)va_arg(status->arg,long double):va_arg(status->arg,double);
 int length=port_xbox_float_body(body,value,kind,status->prec,(status->flags&E_alt)!=0,&negative,&special);
 if(length<0)abort();
 char sign=negative?'-':(status->flags&E_plus)?'+':(status->flags&E_space)?' ':0;
 size_t total=(size_t)length+(sign!=0),padding=status->width>total?status->width-total:0;
 int left=(status->flags&E_minus)!=0,zero=!left&&!special&&(status->flags&E_zero)!=0;
 if(!left&&!zero)for(size_t i=0;i<padding;++i){PUT(' ');++status->current;}
 if(sign){PUT(sign);++status->current;}
 if(zero)for(size_t i=0;i<padding;++i){PUT('0');++status->current;}
 for(int i=0;i<length;++i){PUT(body[i]);++status->current;}
 if(left)for(size_t i=0;i<padding;++i){PUT(' ');++status->current;}
 if(status->stream==NULL&&status->i>=status->n&&status->n>0)status->s[status->n-1]='\\0';
}
"""
once(b"const char * _PDCLIB_print(",helper+b"\nconst char * _PDCLIB_print(")
once(b"    /* Optional precision */",b"    unsigned int float_zero = status->flags & E_zero;\n    /* Optional precision */")
once(b"        case 'f':\n        case 'F':\n        case 'e':\n        case 'E':\n        case 'g':\n        case 'G':\n            break;\n        case 'a':\n        case 'A':\n            break;",b"        case 'f':\n        case 'F':\n        case 'e':\n        case 'E':\n        case 'g':\n        case 'G':\n            status->flags |= float_zero;\n            port_floatformat(*spec,status);\n            return ++spec;\n        case 'a':\n        case 'A':\n            abort();")
pathlib.Path(sys.argv[2]).write_bytes(data)
