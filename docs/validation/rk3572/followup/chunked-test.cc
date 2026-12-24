#include "rknn3_api.h"
#include "Tokenizer.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

struct Embedding {
    int fd=-1; size_t bytes=0, width=0, vocab=0; void* data=MAP_FAILED;
    ~Embedding() { if(data!=MAP_FAILED) munmap(data,bytes); if(fd>=0) close(fd); }
    void open_file(const char* path, int vocabulary, size_t dimension) {
        fd=open(path,O_RDONLY); if(fd<0) throw std::runtime_error("embedding open failed");
        struct stat st{}; if(fstat(fd,&st)) throw std::runtime_error("embedding stat failed");
        bytes=st.st_size; width=dimension;
        if(!width || bytes%(width*2)) throw std::runtime_error("embedding dimension mismatch");
        vocab=bytes/(width*2);
        if(vocab<static_cast<size_t>(vocabulary)) throw std::runtime_error("embedding vocabulary too small");
        data=mmap(nullptr,bytes,PROT_READ,MAP_PRIVATE,fd,0);
        if(data==MAP_FAILED) throw std::runtime_error("embedding mmap failed");
    }
};
struct Result { std::vector<int32_t> tokens; bool error=false; };
int result_callback(void* p,RKLLMResult* result,LLMCallState state) {
    auto& out=*static_cast<Result*>(p);
    if(state==RKLLM_RUN_ERROR) out.error=true;
    if(state==RKLLM_RUN_NORMAL && result && result->num_tokens>0)
        out.tokens.insert(out.tokens.end(),result->token_ids,result->token_ids+result->num_tokens);
    return 0;
}
int embed_callback(void* p,int32_t* tokens,uint64_t count,void* output,uint64_t bytes) {
    auto& e=*static_cast<Embedding*>(p);
    if(bytes!=count*e.width*2) return -1;
    for(size_t n=0;n<count;++n) {
        if(tokens[n]<0 || static_cast<size_t>(tokens[n])>=e.vocab) return -1;
        memcpy(static_cast<char*>(output)+n*e.width*2,static_cast<char*>(e.data)+tokens[n]*e.width*2,e.width*2);
    }
    return 0;
}
int tokenize_callback(void* p,const char* text,int32_t length,int32_t* out,int32_t capacity) {
    return static_cast<Tokenizer*>(p)->Tokenize(text,length,out,capacity);
}
void check(int ret,const char* operation) {
    if(ret<0) throw std::runtime_error(std::string(operation)+" failed ret="+std::to_string(ret));
}
int main(int argc,char** argv) {
    setvbuf(stdout,nullptr,_IOLBF,0);
    if(argc!=8) { std::cerr<<"model weight vocab embed kind chunk prompt-file\n"; return 2; }
    rknn3_context context=0; rknn3_session* session=nullptr;
    std::vector<rknn3_tensor_mem*> memories;
    int status=1;
    std::unique_ptr<Tokenizer> tokenizer; Embedding embedding; Result result;
    try {
        const int chunk=std::stoi(argv[6]);
        if(chunk<1 || chunk>128) throw std::runtime_error("invalid chunk size");
        std::ifstream input(argv[7]);
        if(!input) throw std::runtime_error("prompt file open failed");
        std::string prompt((std::istreambuf_iterator<char>(input)),{});
        tokenizer.reset(new Tokenizer(TOKENIZER_BACKEND_LLAMA,argv[3]));
        VocabInfo vocab{};
        if(!tokenizer->GetVocabInfo(&vocab) || vocab.vocab_size<=0) throw std::runtime_error("vocabulary invalid");
        std::vector<int32_t> tokens(1024);
        int count=tokenizer->Tokenize(prompt.data(),prompt.size(),tokens.data(),tokens.size());
        if(count<=0 || count>512) throw std::runtime_error("invalid prompt token count");
        tokens.resize(count);
        std::cout<<"prompt_tokens="<<tokens.size()<<" chunk="<<chunk<<"\n";
        check(rknn3_init(&context,nullptr),"init");
        check(rknn3_load_model_from_path(context,argv[1],argv[2]),"load");
        const std::string memory_mode=std::getenv("RKNN3_DIAG_INTERNAL")?std::getenv("RKNN3_DIAG_INTERNAL"):"cacheable";
        std::cout<<"internal_memory="<<memory_mode<<"\n";
        rknn3_config config{}; config.run_core_mask=1; config.user_mem_internal=memory_mode=="managed"?0:1;
        check(rknn3_model_init(context,&config),"model_init");
        rknn3_llm_config model{};
        check(rknn3_query(context,RKNN3_QUERY_LLM_CONFIG,&model,sizeof(model)),"query llm config");
        embedding.open_file(argv[4],vocab.vocab_size,model.embedding_dim);
        std::cout<<"model_type="<<model.model_type<<" embedding_width="<<model.embedding_dim<<" model_vocab="<<model.vocab_size<<" tokenizer_vocab="<<vocab.vocab_size<<"\n";
        uint32_t cores=0;
        check(rknn3_query(context,RKNN3_QUERY_CORE_NUMBER,&cores,sizeof(cores)),"query cores");
        std::vector<rknn3_core_mem_size> sizes(cores);
        check(rknn3_query(context,RKNN3_QUERY_CORE_MEM_SIZE,sizes.data(),sizes.size()*sizeof(sizes[0])),"query memory");
        if(config.user_mem_internal) for(auto& size:sizes) {
            auto* mem=rknn3_create_mem(context,size.internal_size,size.core_id,memory_mode=="noncacheable"?RKNN3_FLAG_MEMORY_NON_CACHEABLE:RKNN3_FLAG_MEMORY_CACHEABLE);
            if(!mem) throw std::runtime_error("internal allocation failed");
            memories.push_back(mem);
        }
        if(config.user_mem_internal) check(rknn3_set_internal_mem(context,memories.data(),memories.size()),"set internal memory");
        rknn3_llm_param params{};
        params.logits_name=const_cast<char*>("logits"); params.max_context_len=1024;
        params.sampling_param.top_k=1; params.sampling_param.top_p=1;
        params.sampling_param.temperature=0; params.sampling_param.repeat_penalty=1;
        params.vocab_info.vocab_size=vocab.vocab_size;
        params.vocab_info.n_special_eos_id=vocab.n_special_eos_id;
        params.vocab_info.n_special_bos_id=vocab.n_special_bos_id;
        memcpy(params.vocab_info.special_eos_id,vocab.special_eos_id,sizeof(vocab.special_eos_id));
        memcpy(params.vocab_info.special_bos_id,vocab.special_bos_id,sizeof(vocab.special_bos_id));
        session=rknn3_session_init(context,&params,1);
        if(!session) throw std::runtime_error("session init failed");
        RKLLMCallback callback{};
        callback.result_callback=result_callback; callback.result_userdata=&result;
        callback.tokenizer_callback=tokenize_callback; callback.tokenizer_userdata=tokenizer.get();
        callback.embed_callback=embed_callback; callback.embed_userdata=&embedding;
        check(rknn3_session_set_callback(session,&callback),"set callback");
        const bool multimodal=std::string(argv[5])=="qwen35";
        auto start=std::chrono::steady_clock::now();
        for(size_t offset=0;offset<tokens.size();) {
            size_t length=std::min(static_cast<size_t>(chunk),tokens.size()-offset);
            const bool final=offset+length==tokens.size();
            rknn3_llm_input tensor{}; tensor.role="user";
            if(multimodal) {
                tensor.input_type=RKNN3_LLM_INPUT_MULTIMODAL;
                tensor.multimodal_input.name="input_embeds";
                tensor.multimodal_input.tokens=tokens.data()+offset;
                tensor.multimodal_input.n_tokens=length;
            } else {
                tensor.input_type=RKNN3_LLM_INPUT_TOKEN;
                tensor.llm_input.name="input_embeds";
                tensor.llm_input.tokens=tokens.data()+offset;
                tensor.llm_input.n_tokens=length;
            }
            rknn3_llm_infer_param run{};
            run.keep_history=1; run.max_new_tokens=final?32:1;
            run.prefill_only=!final; run.disable_sampling=!final;
            std::cout<<"RUN offset="<<offset<<" length="<<length<<" prefill_only="<<run.prefill_only<<"\n";
            check(rknn3_session_run(session,&tensor,1,&run),"session_run");
            if(result.error) throw std::runtime_error("runtime callback reported inference error");
            RKLLMRunState state{};
            check(rknn3_session_query_state(session,&state),"query state");
            std::cout<<"STATE total="<<state.n_total_tokens<<" input="<<state.n_input_tokens<<" output="<<state.n_output_tokens<<"\n";
            offset+=length;
        }
        auto answer=tokenizer->Decode(result.tokens.data(),result.tokens.size());
        double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
        std::cout<<"ANSWER_BEGIN\n"<<answer<<"\nANSWER_END\noutput_tokens="<<result.tokens.size()<<" seconds="<<seconds<<"\n";
        if(result.tokens.size()<3) throw std::runtime_error("not enough generated tokens");
        status=0;
        rknn3_session_destroy(session); session=nullptr;
    } catch(const std::exception& error) { std::cerr<<"ERROR: "<<error.what()<<"\n"; }
    if(session) rknn3_session_destroy(session);
    for(auto* mem:memories) rknn3_destroy_mem(context,mem);
    if(context) rknn3_destroy(context);
    return status;
}
