"""Convert the static LLD image to an EDOS split image with DIR64 relocations."""
from struct import unpack_from,pack
def pack_edos(pe):
    u32=lambda pos:unpack_from('<I',pe,pos)[0]
    coff=u32(60)+4
    count=unpack_from('<H',pe,coff+2)[0]
    opt=coff+20
    if u32(opt+120) or u32(opt+184) or unpack_from('<H',pe,opt)[0]!=523:
        raise ValueError('Expected static PE32+ without imports or TLS')
    entry=u32(opt+16)
    base=unpack_from('<Q',pe,opt+24)[0]
    mem=u32(opt+56)
    image=bytearray(mem)
    split=mem
    end=0
    for i in range(count):
        pos=opt+unpack_from('<H',pe,coff+16)[0]+i*40
        size,rva,n,off=unpack_from('<4I',pe,pos+8)
        if u32(pos+36)&0x80000000:split=min(split,rva)
        image[rva:rva+n]=pe[off:off+n]
        if pe[pos:pos+6]!=b'.reloc':end=max(end,rva+n)
    reloc=[]
    p=u32(opt+152)
    stop=p+u32(opt+156)
    while p<stop:
        page,n=unpack_from('<II',image,p)
        if n<8 or p+n>stop:raise ValueError('Bad relocation block')
        for a in unpack_from('<%dH'%((n-8)//2),image,p+8):
            if not a:continue
            if a>>12!=10:raise ValueError('unsupported relocation')
            reloc.append(page+(a&4095))
        p+=n
    return pack('<IHHQQQQIIQQ',0x534f4445,1,31,entry,end,mem,end+64,len(reloc),4194304,base,split)+image[:end]+pack('<%dQ'%len(reloc),*sorted(reloc))
if __name__=='__main__':
    from pathlib import Path
    import sys
    Path(sys.argv[2]).write_bytes(pack_edos(Path(sys.argv[1]).read_bytes()))
