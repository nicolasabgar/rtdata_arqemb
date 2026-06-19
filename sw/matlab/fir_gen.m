ts = 236E-6;
fs = 1/ts;
[nideal,Wn,beta,ftype] = kaiserord([1000 1200],[1 0],...
    [1 1],fs);

n = 5;

b = fir1(n,Wn,ftype,kaiser(n+1,beta),'noscale');
freqz(b,1,[],fs);
