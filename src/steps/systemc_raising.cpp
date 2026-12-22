
#include "systemc_raising.hpp"
#include "clean_up.hpp"
#include "tree/cpptree.hpp"
#include "tree/sctree.hpp"
#include "tree/typeof.hpp"
#include "pattern_helpers.hpp"

using namespace CPPTree;
using namespace SCTree;
using namespace Steps;


RaiseSCClass::RaiseSCClass( TreePtr< Type > lr_sctype )
{
    auto delta = MakePatternNode<DeltaAgent, Node>();
    auto s_program = MakePatternNode< CodeUnit >();
    auto r_program = MakePatternNode< CodeUnit >();
    auto decls = MakePatternNode<StarAgent, Declaration>();
    auto s_class = MakePatternNode< Class >();
    auto s_token = MakePatternNode< SpecificTypeIdentifierByNameAgent >( lr_sctype->GetLoweredIdOrMacroName() );                
    auto r_embedded = MakePatternNode<EmbeddedSearchReplaceAgent, Node>( delta, s_token, lr_sctype );    
    auto s_decls = MakePatternNode<StarAgent, Declaration>();
    auto s_bases = MakePatternNode<StarAgent, Base>();
        
    // Eliminate the declaration that came from isystemc.h
    delta->through = s_program;
    delta->overlay = r_program;
    s_program->members = (decls, s_class);
    s_class->identifier = s_token;
    s_class->members = (s_decls);
    s_class->bases = (s_bases); 
        
    r_program->members = (decls);          
       
    Configure( COMPARE_REPLACE, delta, r_embedded );
}


RaiseSCHierarchicalClass::RaiseSCHierarchicalClass( TreePtr< SCRecord > lr_scclass )
{
    auto delta = MakePatternNode<DeltaAgent, Node>();
    auto s_program = MakePatternNode< CodeUnit >();
    auto r_program = MakePatternNode< CodeUnit >();
    auto decls = MakePatternNode<StarAgent, Declaration>();
    auto l_decls = MakePatternNode<StarAgent, Declaration>();
    auto l_bases = MakePatternNode<StarAgent, Base>();
    auto s_class = MakePatternNode< Class >();
    auto ls_class = MakePatternNode< Class >();
    auto ls_base = MakePatternNode< Base >();
    auto l_tid = MakePatternNode< TypeIdentifier >();
    auto s_token = MakePatternNode< SpecificTypeIdentifierByNameAgent >( lr_scclass->GetLoweredIdOrMacroName() ); 
    auto r_embedded = MakePatternNode<EmbeddedSearchReplaceAgent, Node>( delta, ls_class, lr_scclass );    
    auto s_decls = MakePatternNode<StarAgent, Declaration>();
    auto s_bases = MakePatternNode<StarAgent, Base>();

    // Eliminate the declaration that came from isystemc.h
    delta->through = s_program;
    delta->overlay = r_program;
    s_program->members = (decls, s_class);
    s_class->identifier = s_token;        
    s_class->members = (s_decls);
    s_class->bases = (s_bases);     
    r_program->members = (decls);   
    
    ls_class->identifier = l_tid;       
    ls_class->members = (l_decls);
    ls_class->bases = (l_bases, ls_base);       
    ls_base->record = s_token;
    ls_base->access = MakePatternNode<Public>();
    lr_scclass->identifier = l_tid;       
    lr_scclass->members = (l_decls);
    lr_scclass->bases = (l_bases);
       
    Configure( COMPARE_REPLACE, delta, r_embedded );
}


RaiseSCDynamic::RaiseSCDynamic( TreePtr<SCDynamicFunction> r_dynamic )
{
    auto s_call = MakePatternNode<Call>();
    auto s_args = MakePatternNode<MapArgumentation>();
    auto s_arg = MakePatternNode< IdValuePair >();
    auto s_token = MakePatternNode< SpecificAssetIdentifierByNameAgent >( r_dynamic->GetLoweredIdOrMacroName() ); 
    auto s_param_id = MakePatternNode< SpecificAssetIdentifierByNameAgent >( "p1" ); 
    auto eexpr = MakePatternNode<TransformOfAgent, Expression>( &TypeOf::instance ); 
                    
    s_call->callee = s_token;       
    s_call->argumentation = s_args;
    s_args->arguments = (s_arg);
    s_arg->key = s_param_id;
    s_arg->value = eexpr;
    eexpr->pattern = MakePatternNode<Event>();
    r_dynamic->event = eexpr;       
      
    Configure( SEARCH_REPLACE, s_call, r_dynamic );
}


RaiseSCStatic::RaiseSCStatic( TreePtr<SCFunction> r_static )
{
    auto s_call = MakePatternNode<Call>();
    auto s_args = MakePatternNode<MapArgumentation>();
    auto s_token = MakePatternNode< SpecificAssetIdentifierByNameAgent >( r_static->GetLoweredIdOrMacroName() ); 
                      
    s_call->callee = s_token;   
    s_call->argumentation = s_args;       
    //s_args->arguments = ();       
       
    Configure( SEARCH_REPLACE, s_call, r_static );
}


RaiseSCDelta::RaiseSCDelta( TreePtr<SCFunction> r_delta )
{
    auto s_call = MakePatternNode<Call>();
    auto s_args = MakePatternNode<MapArgumentation>();
    auto s_arg = MakePatternNode< IdValuePair >();
    auto s_token = MakePatternNode< SpecificAssetIdentifierByNameAgent >( r_delta->GetLoweredIdOrMacroName() ); 
    auto s_param_id = MakePatternNode< SpecificAssetIdentifierByNameAgent >( "p1" ); 
    auto s_arg_id = MakePatternNode< SpecificAssetIdentifierByNameAgent >( "SC_ZERO_TIME" ); 
                    
    s_call->callee = s_token;       
    s_call->argumentation = s_args;
    s_args->arguments = (s_arg);
    s_arg->key = s_param_id;
    s_arg->value = s_arg_id;
      
    // TODO This is the last trans to remove calls to r_delta->GetLoweredIdOrMacroName(), so   
    // clear the declaration away.
      
    Configure( SEARCH_REPLACE, s_call, r_delta );
}


RaiseTerminationFunction::RaiseTerminationFunction( TreePtr<TerminationFunction> r_tf )
{
    auto event = MakePatternNode< Expression >();
    auto s_call = MakePatternNode<Call>();
    auto s_args = MakePatternNode<MapArgumentation>();
    auto s_arg = MakePatternNode< IdValuePair >();
    auto s_token = MakePatternNode< SpecificAssetIdentifierByNameAgent >( r_tf->GetLoweredIdOrMacroName() ); 
    auto s_param_id = MakePatternNode< SpecificAssetIdentifierByNameAgent >( "exit_code" ); 
            
    s_call->callee = s_token;       
    s_call->argumentation = s_args;
    s_args->arguments = (s_arg);
    s_arg->key = s_param_id;
    s_arg->value = event;
    r_tf->code = event;       
      
    // TODO clear the declaration away.      
      
    Configure( SEARCH_REPLACE, s_call, r_tf );
}


RaiseSCProcess::RaiseSCProcess( TreePtr< Process > lr_scprocess )
{
    auto delta = MakePatternNode<DeltaAgent, Node>();
    auto s_program = MakePatternNode< CodeUnit >();
    auto r_program = MakePatternNode< CodeUnit >();
    auto decls = MakePatternNode<StarAgent, Declaration>();
    auto l_decls = MakePatternNode<StarAgent, Declaration>();
    auto l_cdecls = MakePatternNode<StarAgent, Declaration>();
    auto s_instance = MakePatternNode< Global >();
    auto ls_comp = MakePatternNode< Compound >();
    auto lr_comp = MakePatternNode< Compound >();
    auto l_module = MakePatternNode< Module >();
    auto l_module_id = MakePatternNode<TypeIdentifier>();
    auto ls_pcall = MakePatternNode<Call>();
    auto ls_pargs = MakePatternNode<MapArgumentation>();
    auto ls_arg = MakePatternNode< IdValuePair >();
    auto l_overcons = MakePatternNode<DeltaAgent, Instance>();
    auto l_overproc = MakePatternNode<DeltaAgent, Resource>();
    auto ls_cons = MakePatternNode< Constructor >();
    auto lr_cons = MakePatternNode< Constructor >();
    auto ls_process = MakePatternNode< Member >();
    auto l_pre = MakePatternNode<StarAgent, Statement>();
    auto l_post = MakePatternNode<StarAgent, Statement>();
    auto l_id = MakePatternNode< AssetIdentifier >();
    auto l_body = MakePatternNode< Initialiser >();
    auto l_bases = MakePatternNode<StarAgent, Base>();
    auto l_ident = MakePatternNode<AssetIdentifier>();
    auto s_token = MakePatternNode< SpecificAssetIdentifierByNameAgent >( lr_scprocess->GetLoweredIdOrMacroName() ); 
    auto s_arg_id = MakePatternNode< SpecificAssetIdentifierByNameAgent >( "func" );
    auto r_embedded = MakePatternNode<EmbeddedSearchReplaceAgent, Node>( delta, l_module, l_module );            
    auto ls_ctype_param = MakePatternNode<Parameter>();
    auto lr_ctype_param = MakePatternNode<Parameter>();
    auto l_ctype_type = MakePatternNode<Type>();
    auto l_ctype_id = MakePatternNode<AssetIdentifier>();
    
    // Eliminate the declaration that came from isystemc.h
    delta->through = s_program;
    delta->overlay = r_program;
    s_program->members = (decls, s_instance);
    s_instance->permission = MakePatternNode<NonConst>();
    s_instance->identifier = s_token;        
    s_instance->type = MakePatternNode<Callable>(); // just narrow things a little        
    r_program->members = (decls);   
            
    l_module->identifier = l_module_id;
    l_module->members = (l_overcons, l_overproc, l_decls);
    l_module->bases = (l_bases);
    l_overcons->through = ls_cons;   
    ls_cons->record_id = l_module_id;
    ls_cons->dispatch = MakePatternNode<NonVirtual>();
    ls_cons->permission = MakePatternNode<NonConst>();
    ls_cons->identifier = l_ident;
    ls_cons->initialiser = ls_comp;

    ls_comp->statements = (l_pre, ls_pcall, l_post);
    ls_cons->params = (ls_ctype_param); // one parameter
    ls_ctype_param->type = l_ctype_type;
    ls_ctype_param->identifier = l_ctype_id;
    ls_ctype_param->permission = MakePatternNode<NonConst>();
    ls_ctype_param->initialiser = MakePatternNode<Uninitialised>();
    ls_pcall->callee = s_token;
    ls_pcall->argumentation = ls_pargs;
    ls_pargs->arguments = (ls_arg);
    ls_arg->key = s_arg_id;
    ls_arg->value = l_id;
    l_overcons->overlay = lr_cons;
    lr_cons->record_id = l_module_id;
    lr_cons->dispatch = MakePatternNode<NonVirtual>();
    lr_cons->permission = MakePatternNode<NonConst>();    
    lr_cons->identifier = l_ident;
    lr_cons->initialiser = lr_comp;

    lr_comp->statements = (l_pre, l_post);
    lr_cons->params = (lr_ctype_param); // one parameter
    lr_ctype_param->type = l_ctype_type;
    lr_ctype_param->identifier = l_ctype_id;
    lr_ctype_param->permission = MakePatternNode<NonConst>();
    lr_ctype_param->initialiser = MakePatternNode<Uninitialised>();

    // Rule #910: SC processes to be Member, with NonVirtual and Private
    l_overproc->through = ls_process;
    l_overproc->overlay = lr_scprocess;
    ls_process->dispatch = MakePatternNode<NonVirtual>();
    ls_process->access = MakePatternNode<Private>();
    ls_process->permission = MakePatternNode<NonConst>();
    ls_process->identifier = l_id;
    ls_process->initialiser = l_body;
    ls_process->type = MakePatternNode<Callable>();
    lr_scprocess->access = MakePatternNode<Private>();
    lr_scprocess->permission = MakePatternNode<NonConst>();
    lr_scprocess->initialiser = l_body;
    
    Configure( COMPARE_REPLACE, delta, r_embedded );
}


RaiseSCDeltaCount::RaiseSCDeltaCount()
{
    auto r_delta_count = MakePatternNode<DeltaCount>();

    auto s_call = MakePatternNode<Call>();
    auto s_args = MakePatternNode<MapArgumentation>();
    auto s_token = MakePatternNode< SpecificAssetIdentifierByNameAgent >( r_delta_count->GetLoweredIdOrMacroName() );                
                
    s_call->callee = s_token;
    s_call->argumentation = s_args;
    //s_args->arguments = (); // no operands
       
    Configure( SEARCH_REPLACE, s_call, r_delta_count );
}


RaiseSCNotifyImmediate::RaiseSCNotifyImmediate()
{
    auto s_call = MakePatternNode<Call>();
    auto s_args = MakePatternNode<MapArgumentation>();
    auto s_lookup = MakePatternNode<Lookup>();
    auto s_event = MakePatternNode<Event>();
    auto r_notify = MakePatternNode<NotifyImmediate>();
    auto s_token = MakePatternNode< SpecificAssetIdentifierByNameAgent >( r_notify->GetLoweredIdOrMacroName() );                
    auto eexpr = MakePatternNode<TransformOfAgent, Expression>( &TypeOf::instance ); 
    //MakePatternNode< Expression > eexpr; 
            
    s_call->callee = s_lookup;
    s_call->argumentation = s_args;
    //s_args->arguments = ();
    s_lookup->object = eexpr;          
    eexpr->pattern = s_event;     // ensure base really evaluates to an event 
    s_lookup->member = s_token;        

    r_notify->event = eexpr;
       
    Configure( SEARCH_REPLACE, s_call, r_notify );
}


RaiseSCNotifyDelta::RaiseSCNotifyDelta()
{
    auto s_call = MakePatternNode<Call>();
    auto s_args = MakePatternNode<MapArgumentation>();
    auto s_lookup = MakePatternNode<Lookup>();
    auto s_event = MakePatternNode<Event>();
    auto r_notify = MakePatternNode<NotifyDelta>();
    auto s_arg = MakePatternNode<IdValuePair>();
    auto s_zero_token = MakePatternNode< SpecificAssetIdentifierByNameAgent >( "SC_ZERO_TIME" );                
    auto s_arg_id = MakePatternNode< SpecificAssetIdentifierByNameAgent >( "p1" ); 
    auto s_token = MakePatternNode< SpecificAssetIdentifierByNameAgent >( r_notify->GetLoweredIdOrMacroName() );                
    auto eexpr = MakePatternNode<TransformOfAgent, Expression>( &TypeOf::instance ); 
    //MakePatternNode< Expression > eexpr; 
            
    s_call->callee = s_lookup;
    s_call->argumentation = s_args;
    s_args->arguments = (s_arg);
    s_arg->key = s_arg_id;
    s_arg->value = s_zero_token;        
    s_lookup->object = eexpr;          
    eexpr->pattern = s_event;     // ensure base really evaluates to an event 
    s_lookup->member = s_token;        

    r_notify->event = eexpr;
       
    Configure( SEARCH_REPLACE, s_call, r_notify );
}


RemoveEmptyModuleConstructors::RemoveEmptyModuleConstructors()
{
    auto module_typeid = MakePatternNode< TypeIdentifier >();
    auto stuff = MakePatternNode<StuffAgent, Scope>();
    auto delta = MakePatternNode<DeltaAgent, Scope>();
    auto decls = MakePatternNode<StarAgent, Declaration>();
    auto l_decls = MakePatternNode<StarAgent, Declaration>();
    auto l_pre = MakePatternNode<StarAgent, MemberInitialiser>();
    auto l_post = MakePatternNode<StarAgent, MemberInitialiser>();
    auto s_cons = MakePatternNode< Constructor >();
    auto s_comp = MakePatternNode< Compound >();
    auto s_constructor_id = MakePatternNode< AssetIdentifier >();
    auto l_constructor_id = MakePatternNode< AssetIdentifier >();
    auto s_params = MakePatternNode<StarAgent, Parameter>();
    auto l_params = MakePatternNode<StarAgent, Parameter>();
    auto s_module = MakePatternNode< Module >();
    auto r_module = MakePatternNode< Module >();
    auto l1s_memb_init = MakePatternNode<MemberInitialiser>();
    auto l1s_cons_init = MakePatternNode<Call>();    
    auto l1s_cons_args = MakePatternNode<MapArgumentation>();
    auto l3_instance = MakePatternNode<Instance>();  
    auto l3_delta = MakePatternNode<DeltaAgent, Initialiser>();  
    auto l3s_construct_init = MakePatternNode<Call>();
    auto l3s_construct_args = MakePatternNode<MapArgumentation>();
    auto l_record = MakePatternNode<Module>();  
    auto l_record_typeid = MakePatternNode<TypeIdentifier>();
    auto l_record_bases = MakePatternNode<StarAgent, Base>();
    auto l_record_decls = MakePatternNode<StarAgent, Declaration>();
    auto ls_member = MakePatternNode<Constructor>();  
    auto lr_member = MakePatternNode<Constructor>();  
    auto l_delta = MakePatternNode<DeltaAgent, Member>();

    auto bases = MakePatternNode<StarAgent, Base>();
    auto r_embedded_3 = MakePatternNode<EmbeddedSearchReplaceAgent, Node>( stuff, l3_instance, l3_instance );            
    auto r_embedded_1 = MakePatternNode<EmbeddedSearchReplaceAgent, Node>( r_embedded_3, l_record );            
                    
    // dispense with an empty constructor                 
    stuff->terminus = delta;
    delta->through = s_module;
    delta->overlay = r_module;
    s_module->identifier = module_typeid;
    s_module->bases = (bases);
    s_module->members = (s_cons, decls);
    s_cons->record_id = module_typeid;
    s_cons->dispatch = MakePatternNode<NonVirtual>();
    s_cons->permission = MakePatternNode<NonConst>();
    s_cons->initialiser = s_comp;
    s_cons->identifier = s_constructor_id;
    s_cons->params = (s_params); // any parameters
    r_module->members = (decls);
    r_module->bases = (bases);
    r_module->identifier = module_typeid;
            
    // Embedded 1: dispense with any calls to s_constructor_id from member inits
    l_record->identifier = l_record_typeid;
    l_record->bases = (l_record_bases);
    l_record->members = (l_delta, l_record_decls);
    l_delta->through = ls_member;
    ls_member->record_id = l_record_typeid;
	ls_member->identifier = l_constructor_id;
    ls_member->dispatch = MakePatternNode<NonVirtual>();
    ls_member->permission = MakePatternNode<NonConst>();
    ls_member->params = (l_params); // any parameters
    ls_member->memb_inits = (l_pre, l1s_memb_init, l_post);
	l1s_memb_init->initialiser = l1s_cons_init;
	l1s_cons_init->callee = s_constructor_id;
	l1s_cons_init->argumentation = l1s_cons_args;
	l1s_cons_args->arguments = MakePatternNode<StarAgent, IdValuePair>();
    l_delta->overlay = lr_member;
    lr_member->record_id = l_record_typeid;
	lr_member->identifier = l_constructor_id;
    lr_member->dispatch = MakePatternNode<NonVirtual>();
    lr_member->permission = MakePatternNode<NonConst>();
    lr_member->params = (l_params); // any parameters
    lr_member->memb_inits = (l_pre, l_post);

    // Embedded 3: dispense with any init constructs using s_constructor_id
    l3_instance->permission = MakePatternNode<NonConst>();
    l3_instance->type = module_typeid;
    l3_instance->initialiser = l3_delta;
	
	l3_delta->through = l3s_construct_init;
	l3s_construct_init->callee = s_constructor_id;
	l3s_construct_init->argumentation = l3s_construct_args;
	l3s_construct_args->arguments = MakePatternNode<StarAgent, IdValuePair>();
	
    l3_delta->overlay = MakePatternNode< Uninitialised >();
            
    Configure( COMPARE_REPLACE, stuff, r_embedded_1 );
}


RemoveVoidInstances::RemoveVoidInstances()
{
	// Removes two different cases of void being used as a type (with no declarator).
	// One as an instance type, and another as a parameter type. Both would be illegal in
	// C and I suppose previous steps were generating these. HOWEVER tests still pass
	// without this step. Not too keen on the CallableParams which requires a short-form explicit.
    auto s_program = MakePatternNode<CodeUnit>();
    auto r_program = MakePatternNode<CodeUnit>();
    auto decls = MakePatternNode<StarAgent, Declaration>();
    auto s_instance = MakePatternNode<Global>();
    auto s_any = MakePatternNode<DisjunctionAgent, Type>();
    auto s_callable = MakePatternNode<CallableParams>();
    auto s_params = MakePatternNode<StarAgent, Parameter>();
    auto s_void_param = MakePatternNode<Parameter>();
    
    // Eliminate the declaration that came from isystemc.h
    s_program->members = (decls, s_instance);
    s_instance->permission = MakePatternNode<NonConst>();    
    s_instance->type = s_any;
    s_any->disjuncts = (s_callable, MakePatternNode<Void>() ); // match void instances (pointless) or functions as below...
    s_callable->params = (s_params, s_void_param); // one void param is enough, but don't match on zero params
    s_void_param->permission = MakePatternNode<NonConst>();    
    s_void_param->type = MakePatternNode<Void>();
    
    r_program->members = (decls);   
       
    Configure( COMPARE_REPLACE, s_program, r_program );
}


RemoveSCPrototypes::RemoveSCPrototypes()
{
    auto s_program = MakePatternNode<CodeUnit>();
    auto r_program = MakePatternNode<CodeUnit>();
    auto decls = MakePatternNode<StarAgent, Declaration>();
    auto s_any = MakePatternNode<DisjunctionAgent, Instance>();
    
    auto s_cease_inst = MakePatternNode<Global>();
    auto s_cease_type = MakePatternNode<Function>();   
    auto s_cease_param = MakePatternNode<Parameter>();   
    auto s_exit_inst = MakePatternNode<Global>();
    auto s_exit_type = MakePatternNode<Function>();   
    auto s_exit_param = MakePatternNode<Parameter>();   
    auto s_wait_inst = MakePatternNode<Global>();
    auto s_wait_type = MakePatternNode<Function>();   
    auto s_wait_param = MakePatternNode<Parameter>();   
    auto s_next_trigger_inst = MakePatternNode<Global>();
    auto s_next_trigger_type = MakePatternNode<Function>();   
    auto s_next_trigger_param = MakePatternNode<Parameter>();   
    auto s_delta_count_inst = MakePatternNode<Global>();
    auto s_delta_count_type = MakePatternNode<Function>();   

    auto s_unsigned_char = MakePatternNode<Unsigned>();   
    auto s_int = MakePatternNode<Signed>();   
    auto s_int2 = MakePatternNode<Signed>();   
    auto s_int3 = MakePatternNode<Signed>();   
    
    s_program->members = (decls, s_any);
    s_any->disjuncts = (s_cease_inst, s_exit_inst, s_wait_inst, s_next_trigger_inst, s_delta_count_inst);
    
    // void cease( unsigned char exit_code );
	s_cease_inst->permission = MakePatternNode<NonConst>();        
    s_cease_inst->identifier = MakePatternNode< SpecificAssetIdentifierByNameAgent >( "cease" ); 
    s_cease_inst->type = s_cease_type;
    s_cease_type->return_type = MakePatternNode<Void>();
    s_cease_type->params = (s_cease_param);
	s_cease_param->permission = MakePatternNode<NonConst>();        
    s_cease_param->type = s_unsigned_char;
    s_unsigned_char->width = MakePatternNode<SpecificInteger>((int)TypeDb::char_bits);
    s_cease_param->identifier = MakePatternNode<SpecificAssetIdentifierByNameAgent>( "exit_code" );   
    s_cease_param->initialiser = MakePatternNode<Uninitialised>();   
    s_cease_param->permission = MakePatternNode<NonConst>();

    // void exit( int exit_code );
	s_exit_inst->permission = MakePatternNode<NonConst>();        
    s_exit_inst->identifier = MakePatternNode< SpecificAssetIdentifierByNameAgent >( "exit" ); 
    s_exit_inst->type = s_exit_type;
    s_exit_type->return_type = MakePatternNode<Void>();
    s_exit_type->params = (s_exit_param);
	s_exit_param->permission = MakePatternNode<NonConst>();        
    s_exit_param->type = s_int;
    s_int->width = MakePatternNode<SpecificInteger>(TypeDb::int_bits);
    s_exit_param->identifier = MakePatternNode<SpecificAssetIdentifierByNameAgent>( "exit_code" );   
    s_exit_param->initialiser = MakePatternNode<Uninitialised>();   
    s_exit_param->permission = MakePatternNode<NonConst>();
    
    // void wait( int p1 );
	s_wait_inst->permission = MakePatternNode<NonConst>();        
    s_wait_inst->identifier = MakePatternNode< SpecificAssetIdentifierByNameAgent >( "wait" ); 
    s_wait_inst->type = s_wait_type;
    s_wait_type->return_type = MakePatternNode<Void>();
    s_wait_type->params = (s_wait_param);
	s_wait_param->permission = MakePatternNode<NonConst>();        
    s_wait_param->type = s_int2;
    s_int2->width = MakePatternNode<SpecificInteger>(TypeDb::int_bits);
    s_wait_param->identifier = MakePatternNode<SpecificAssetIdentifierByNameAgent>( "p1" );   
    s_wait_param->initialiser = MakePatternNode<Uninitialised>();   
    s_wait_param->permission = MakePatternNode<NonConst>();
    
    // void next_trigger( int p1 );
	s_next_trigger_inst->permission = MakePatternNode<NonConst>();        
    s_next_trigger_inst->identifier = MakePatternNode< SpecificAssetIdentifierByNameAgent >( "next_trigger" ); 
    s_next_trigger_inst->type = s_next_trigger_type;
    s_next_trigger_type->return_type = MakePatternNode<Void>();
    s_next_trigger_type->params = (s_next_trigger_param);
	s_next_trigger_param->permission = MakePatternNode<NonConst>();        
    s_next_trigger_param->type = s_int3;
    s_int3->width = MakePatternNode<SpecificInteger>(TypeDb::int_bits);
    s_next_trigger_param->identifier = MakePatternNode<SpecificAssetIdentifierByNameAgent>( "p1" );   
    s_next_trigger_param->initialiser = MakePatternNode<Uninitialised>();   
    s_next_trigger_param->permission = MakePatternNode<NonConst>();

    // void sc_delta_count();
	s_delta_count_inst->permission = MakePatternNode<NonConst>();        
    s_delta_count_inst->identifier = MakePatternNode< SpecificAssetIdentifierByNameAgent >( "sc_delta_count" ); 
    s_delta_count_inst->type = s_delta_count_type;
    s_delta_count_type->return_type = MakePatternNode<Integral>(); // Some kind of integer (in SC it's a sc_dt::uint64) 
    //s_delta_count_type->params = ();
    
    r_program->members = (decls);   

    Configure( COMPARE_REPLACE, s_program, r_program );
}


void SystemCRaising::Build( vector< shared_ptr<VNStep> > *sequence )
{
    sequence->push_back( make_shared<RaiseSCClass>( MakePatternNode<Event>() ) );
    sequence->push_back( make_shared<RaiseSCHierarchicalClass>( MakePatternNode<Module>() ) );
    sequence->push_back( make_shared<RaiseSCHierarchicalClass>( MakePatternNode<Interface>() ) );
    sequence->push_back( make_shared<RaiseSCDynamic>( MakePatternNode<WaitDynamic>() ) );
    sequence->push_back( make_shared<RaiseSCStatic>( MakePatternNode<WaitStatic>() ) );
    sequence->push_back( make_shared<RaiseSCDelta>( MakePatternNode<WaitDelta>() ) );
    sequence->push_back( make_shared<RaiseSCDynamic>( MakePatternNode<NextTriggerDynamic>() ) );
    sequence->push_back( make_shared<RaiseSCStatic>( MakePatternNode<NextTriggerStatic>() ) );
    sequence->push_back( make_shared<RaiseSCDelta>( MakePatternNode<NextTriggerDelta>() ) );
    sequence->push_back( make_shared<RaiseTerminationFunction>( MakePatternNode<Exit>() ) );
    sequence->push_back( make_shared<RaiseTerminationFunction>( MakePatternNode<Cease>() ) );
    sequence->push_back( make_shared<RaiseSCProcess>( MakePatternNode<Thread>() ) );
    sequence->push_back( make_shared<RaiseSCProcess>( MakePatternNode<ClockedThread>() ) );
    sequence->push_back( make_shared<RaiseSCProcess>( MakePatternNode<Method>() ) );
    sequence->push_back( make_shared<RaiseSCDeltaCount>() );
    sequence->push_back( make_shared<RaiseSCNotifyImmediate>() );
    sequence->push_back( make_shared<RaiseSCNotifyDelta>() );
    sequence->push_back( make_shared<RemoveEmptyModuleConstructors>() );
    sequence->push_back( make_shared<RemoveVoidInstances>() );
    sequence->push_back( make_shared<RemoveSCPrototypes>() );
    sequence->push_back( make_shared<CleanupUnusedMembers>() );    // for SC_ZERO_TIME
    sequence->push_back( make_shared<CleanupUnusedGlobals>() );    // for SC_ZERO_TIME
}

