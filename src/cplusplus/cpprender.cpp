#include "tree/cpptree.hpp"
#include "helpers/transformation.hpp"
#include "tree/typeof.hpp"
#include "common/trace.hpp"
#include "common/read_args.hpp"
#include "tree/type_data.hpp"
#include "helpers/walk.hpp"
#include "helpers/simple_duplicate.hpp"
#include "tree/misc.hpp"
#include "tree/node_names.hpp"
#include "tree/scope.hpp"
#include "vn/lang/sort_decls.hpp"
#include "vn/agents/agent.hpp"
#include "clang/Parse/DeclSpec.h"
#include "vn/lang/uniquify_identifiers.hpp"
#include "cpprender.hpp"

using namespace std;
using namespace CPPTree;

// Don't like the layout of rendered code?
// There's a .clang-format in repo root.

CppRender::CppRender( string of ) :
	Render( GetDefaultPolicy(), of ) // default policy when rendering to pure C++
{
}


string CppRender::RenderToString( TreePtr<Node> root )
{       
    // Context is used for various lookups but does not need
    // to be a Scope.
    context = root; 
    utils = make_unique<DefaultTransUtils>(context);
    trans_kit = TransKit{ utils.get() };
            
    using namespace placeholders;

    // Make the identifiers unique (does its own tree walk). Be strict about undeclared
    // identifiers - to rename them would be unsafe because we assume there's
    // a declaration ouside of our tree. This actually gets other nodes too but 
    // we'll only look up identifiers.
    UniquifyNames::Policy uniquifier_policy {
	    .name_getter = &Syntax::GetIdentifierName, 
		.include_single_parent = true,
		.include_multi_parent = true,
		.include_designation_named_identifiers = false,
		.preserve_undeclared_ids = true,
		.keywords = AvailableNodeData().GetKeywords()
	};
	
	UniquifyNames identifiers_uniqifier(uniquifier_policy); 

    unique_identifier_names = identifiers_uniqifier.UniquifyAll( trans_kit, context );
    
    Syntax::Policy top_policy = default_policy;
    
    nodes_not_rendered_to_c = 0;
    string s = DoRender( &root, Syntax::Production::PROGRAM, top_policy );
    if( nodes_not_rendered_to_c > 0 )
        s = SSPrintf("#error %d nodes could not be rendered to C\n", nodes_not_rendered_to_c) + s;
    return s;
}	


Syntax::Policy CppRender::GetDefaultPolicy()
{
	Syntax::Policy policy;
	
	// Insert braces to disambiguate stratements eg in case of if/else ambiguity
	policy.boot_statements_using_braces = true;
	
	// This can be necessary to resolve dependencies or at least produce readable code
	policy.can_split_instances = true;
		
	// Local dominants are typically short-form explicit and not c++, so try skipping them (used as attributes)
	policy.hide_local_dominants = true;
	
	// Render constructors and destructors per C++ standard
	policy.hide_xstructor_identifiers = true;
		
	// Render nop as just nothing before a semicolon
	policy.hide_nops = true;
		
	// Eg on a call to a string, dequote the string so it could conform to C++
	policy.conformalise_irregular_callees = true;
	
	// Just use type ids directly (aka abstract declarators)
	policy.disambiguate_type_id = false;

	// Allow invisible things to be rendered as empty strings
	policy.refuse_invisibles = false;

	// We can't render ecxplicit node syntax, so try to render like the parent class
	policy.permit_inherited_keyword = true;

	return policy;
}


string CppRender::OnRefusalToRender( Syntax::Refusal &ex, TreePtr<Node> node, Syntax::Production surround_prod, Syntax::Policy policy )
{
	// If render was unsuccessful, it's a real error for us when rendering to C++.
	// Generate whatever Render would do, and the exception text. 
	// Remember there was trouble so a #error can be generated too.
	nodes_not_rendered_to_c++;
	return Render::OnRefusalToRender(ex, node, surround_prod, policy) + " // " + ex.What() + "\n"; 
}


string CppRender::GetUniqueIdentifierName( TreePtr<Node> id ) const 
{
	ASSERT( unique_identifier_names.contains(id) )
	        (id)
	        (" (\"%s\") missing from unique_identifier_names", id->GetIdentifierName().c_str() );
	return unique_identifier_names.at(id);
}


string CppRender::DispatchTypeAndDeclarator( TreePtr<Node> type, string declarator, 
                                             Syntax::Production declarator_prod, Syntax::Production surround_prod, Syntax::Policy policy,
                                             TreePtr<CPPTree::Permission> constant )
{ 		
	auto type_as_type = TreePtr<CPPTree::Type>::DynamicCast(type);
	ASSERT( type_as_type )(type)(" needs to be a Type"); // Must supply a type

	return type_as_type->GetRenderTypeAndDeclarator( this, declarator, declarator_prod, surround_prod, policy, constant );		
}

