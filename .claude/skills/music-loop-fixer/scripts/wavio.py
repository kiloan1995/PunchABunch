import wave, numpy as np
def read(p):
    w=wave.open(p,'rb'); n=w.getnframes(); ch=w.getnchannels(); sw=w.getsampwidth(); sr=w.getframerate()
    b=w.readframes(n); w.close()
    if sw==2: x=np.frombuffer(b,'<i2').astype(np.float64)/32768
    elif sw==3:
        a=np.frombuffer(b,np.uint8).reshape(-1,3).astype(np.int32); v=a[:,0]|(a[:,1]<<8)|(a[:,2]<<16); v=np.where(v>=1<<23,v-(1<<24),v); x=v/8388608.0
    else: raise Exception(sw)
    return x.reshape(-1,ch),sr,sw
def write(p,x,sr,sw):
    w=wave.open(p,'wb'); w.setnchannels(x.shape[1]); w.setsampwidth(sw); w.setframerate(sr)
    if sw==2:
        y=np.clip(np.round(x*32768),-32768,32767).astype('<i2').tobytes()
    else:
        v=np.clip(np.round(x*8388608),-8388608,8388607).astype(np.int32).reshape(-1); v=v&0xFFFFFF
        y=np.stack([v&255,(v>>8)&255,(v>>16)&255],1).astype(np.uint8).tobytes()
    w.writeframes(y); w.close()
