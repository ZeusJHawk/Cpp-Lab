#include<iostream>
using namespace std;
int main(){
    int a=200;
    int *p=&a;
    //cout<<a<<'\n'<<&a<<'\n'<<p<<'\n'<<*p<<'\n';
    cout<<sizeof(p);
    return 0;
}