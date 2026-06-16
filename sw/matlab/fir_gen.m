fs = 48000000;
[n,Wn,beta,ftype] = kaiserord([1500 2000],[1 0],...
    [1 1],fs);

n = 10;

b = fir1(n,Wn,ftype,kaiser(n+1,beta),'noscale');
freqz(b,1,[],fs)