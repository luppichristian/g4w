/* Fixed primitive timing probe for the pinned T04 stock adapter. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <llama.h>
#include "stock.h"

static void discard_log(enum ggml_log_level level, const char *text, void *context)
{
    (void)level; (void)text; (void)context;
}

static double milliseconds(LARGE_INTEGER start, LARGE_INTEGER end, LARGE_INTEGER frequency)
{
    return (double)(end.QuadPart - start.QuadPart) * 1000.0 / (double)frequency.QuadPart;
}

static int sample(g4w_stock_model *model, int index, LARGE_INTEGER frequency)
{
    static const char expected[] = "The sum of 19 and 23 is 42.";
    char prompt[512], output[512]; int32_t tokens[128];
    size_t prompt_length=0, token_count=0, output_length=0;
    LARGE_INTEGER a,b,c,d; PROCESS_MEMORY_COUNTERS memory={0};
    g4w_stock_status status;
    QueryPerformanceCounter(&a);
    status=g4w_stock_render(model,"You are a precise coding assistant.","Return the sum of 19 and 23.",prompt,sizeof(prompt),&prompt_length);
    QueryPerformanceCounter(&b);
    if(status==G4W_STOCK_OK)status=g4w_stock_tokenize(model,prompt,prompt_length,tokens,128,&token_count);
    QueryPerformanceCounter(&c);
    if(status==G4W_STOCK_OK)status=g4w_stock_generate(model,tokens,token_count,output,sizeof(output),&output_length);
    QueryPerformanceCounter(&d);
    memory.cb=sizeof(memory);
    if(!GetProcessMemoryInfo(GetCurrentProcess(),&memory,sizeof(memory)))return 0;
    {
        int correct=status==G4W_STOCK_OK && output_length==sizeof(expected)-1 && memcmp(output,expected,sizeof(expected)-1)==0;
        printf("%s index=%d status=%d render_ms=%.3f tokenize_ms=%.3f generate_ms=%.3f prompt_tokens=%zu output_bytes=%zu working_set=%llu peak_working_set=%llu correct=%d\n",
               index==0?"WARMUP":"SAMPLE",index,(int)status,milliseconds(a,b,frequency),milliseconds(b,c,frequency),
               milliseconds(c,d,frequency),token_count,output_length,(unsigned long long)memory.WorkingSetSize,
               (unsigned long long)memory.PeakWorkingSetSize,correct);
        return correct;
    }
}

int wmain(int argc,wchar_t **argv)
{
    g4w_stock_model *model=NULL;g4w_stock_status status;LARGE_INTEGER frequency,start,end;int failures=0,i;
    if(argc!=2 || !QueryPerformanceFrequency(&frequency) || !QueryPerformanceCounter(&start))return 2;
    llama_log_set(discard_log,NULL);
    status=g4w_stock_open(argv[1],&model);QueryPerformanceCounter(&end);
    printf("OPEN status=%d milliseconds=%.3f\n",(int)status,milliseconds(start,end,frequency));
    if(status!=G4W_STOCK_OK)return 2;
    if(!sample(model,0,frequency))++failures;
    for(i=1;i<=5;++i)if(!sample(model,i,frequency))++failures;
    g4w_stock_close(model);
    printf("SUMMARY samples=5 failures=%d\n",failures);
    return failures?1:0;
}
