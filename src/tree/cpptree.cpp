
#include "cpptree.hpp"
#include "common/read_args.hpp"
#include "vn/lang/sort_decls.hpp"
#include "vn/lang/render.hpp"
#include "vn/lang/vn_lang.ypp.hpp"
#include "vn/lang/vn_lang.location.hpp"
#include "helpers/simple_duplicate.hpp"
#include "typeof.hpp"
#include "vn/agents/agent.hpp"

#define EXPLICIT_BASE 0

#define DEEP_ACCESS_SPECS

using namespace CPPTree;

//////////////////////////// Property ///////////////////////////////

string Property::RenderScopeResolvingPrefix( VN::RendererInterface *renderer, Syntax::Policy policy )
{
	auto me = TreePtr<Identifier>::DynamicCast( TreePtr<Node>(shared_from_this()) );
	ASSERT(me);			
    TreePtr<Node> scope = renderer->TryGetScope(me);
              
    if( !scope )
        return ""; // either we're not in a scope or id is undeclared
    else if( DynamicTreePtrCast<CodeUnit>( scope ) )
        return "";
    else if( auto e = DynamicTreePtrCast<Enumeration>( scope ) ) // <- for enum
        return e->identifier->RenderScopeResolvingPrefix( renderer, policy );    // omit scope for the enum itself
    else if( auto r = DynamicTreePtrCast<Record>( scope ) ) // <- for class, struct, union
        return renderer->DoRender( &r->identifier, Syntax::Production::PRIMARY_EXPR, policy ) + "::"; 
    else if( DynamicTreePtrCast<CallableParams>( scope ) ||  // <- this is for params
             DynamicTreePtrCast<Compound>( scope ) ||    // <- this is for locals in body
             DynamicTreePtrCast<StatementExpression>( scope ) )    // <- this is for locals in body
        return "";
    else
        return scope->GetTrace()+"::"; // unknown scope
}

//////////////////////////// Qualifier ///////////////////////////////

string Qualifier::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return renderer->DoRenderSignifier(this, policy);
}


Syntax::Token Qualifier::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_QUAL_NODE_KEYWORD;
}


Syntax::Token Qualifier::GetExplicitToken() const
{
	return YY::VNLangParser::token::TOK_EXPLICIT_QUAL;
}

//////////////////////////// Initialiser ///////////////////////////////

Syntax::Production Initialiser::GetMyProductionTerminal() const
{
	return Production::SIGNIFIER;
}


string Initialiser::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{	
	return renderer->DoRenderSignifier(this, policy);
}


Syntax::Token Initialiser::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_INIT_SIGN;
}

//////////////////////////// Uninitialised ///////////////////////////////

Syntax::Production Uninitialised::GetMyProductionTerminal() const
{
	return Production::ANONYMOUS;
}

//////////////////////////// Statement ///////////////////////////////

bool Statement::IsStatemental() const
{
	return true;
}

Syntax::Production Statement::GetMyProductionTerminal() const
{
	return Production::BARE_STMT_DECL;
}


string Statement::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return renderer->DoRenderSignifier(this, policy);
}


Syntax::Token Statement::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_SIMPLE_STMT_SIGN;
}

//////////////////////////// Expression ///////////////////////////////

bool Expression::IsStatemental() const
{
	return false;
}


Syntax::Production Expression::GetMyProductionTerminal() const
{
	return Production::PRIMARY_EXPR;
}


string Expression::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	if( !renderer )
		return "⯁"+Traceable::TypeIdName( *this ); // hack due to Literal::GetName() for graphing TODO fix
	return renderer->DoRenderSignifier(this, policy);
}


Syntax::Token Expression::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_PRIMARY_EXPR_SIGN;
}

//////////////////////////// Type ///////////////////////////////

Syntax::Production Type::GetMyProductionTerminal() const
{
	return Production::PRIMARY_TYPE;

	// GetMyProductionTerminal on types is for non-booted anonymous types eg with auto a = new <here>;
	// Default shall be to stmt_boot (i.e. force parentheses).
	//return Production::BOTTOM_EXPR;
}


Syntax::Production Type::GetOperandInDeclaratorProduction() const
{
	// Most types don't use declarators, so provide a safe default
	return Production::BOTTOM_EXPR;
}


string Type::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return GetRenderTypeSpec(renderer, policy);
}
	
	
// This method STARTS UP the declarator rendering process and can be called by any X::GetRender() that
// needs declarator form.
string Type::UseAnonymousDeclarator(VN::RendererInterface *renderer, Production surround_prod, Policy policy)
{
	// Declarator may be needed so enter declarator vcall but ask for anonymous by
	// setting declarator string to "". This corresponds to a type-id in https://alx71hub.github.io/hcb/ 
	if( policy.disambiguate_type_id )
		surround_prod = Production::BOOT_TYPE;
	string s = GetRenderTypeAndDeclarator( renderer, "", Production::ANONYMOUS, surround_prod, policy, MakeTreeNode<NonConst>() );
	if( policy.disambiguate_type_id )
		s = "⍑(" + s + ")"; 
	return s;
}


// This method (specifically this one on Type::) COMPLETES the declarator rendering process 
// for types that do not participate. Such types implement GetRenderTypeSpec() and 
// neither of GetRenderTypeAndDeclarator() or GetRender()
string Type::GetRenderTypeAndDeclarator( VN::RendererInterface *renderer, string declarator, 
                                         Production, Production, Policy policy,
                                         TreePtr<Node> constant)
{
	auto c2 = TreePtr<Permission>::DynamicCast(constant);	
	string cs = renderer->DoRender(&c2, Production::SPACE_SEP_STMT_DECL, policy);	
	return GetRenderTypeSpec( renderer, policy ) + " " +
		   (cs != "" ? " "+cs : "") + 
	       (declarator != "" ? " "+declarator : "");
}                                           


// Render the type. In declarator grammar, this is just the part on the left of the 
// actual declarator.
string Type::GetRenderTypeSpec( VN::RendererInterface *renderer, Policy policy )
{
	// This would be a type-specifier-seq in https://alx71hub.github.io/hcb/ 
	// Try GetKeyword() for simple keyword types eg bool, void. Otherwise 
	// this method should be overloaded, otherwise Type::GetRender() will do
	// something ugly with ⍑
	return renderer->DoRenderSignifier(this, policy);
}


bool Type::IsType() const
{
	return true;
}


Syntax::Token Type::GetExplicitToken() const
{
	return YY::VNLangParser::token::TOK_EXPLICIT_TYPE;
}


Syntax::Token Type::GetIdByNameToken() const
{
	return YY::VNLangParser::token::TOK_ID_BY_NAME_TYPE;	
}


Syntax::Token Type::GetIdBuilderToken() const
{
	return YY::VNLangParser::token::TOK_ID_BUILDER_TYPE;	
}


Syntax::Token Type::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_TYPE_SIGN;
}

//////////////////////////// Declaration ///////////////////////////////

TreePtr<Node> Declaration::OnQualifiers( const list<QualBlock> &quals )
{
	for( const QualBlock &q : quals )
	{
		switch( q.cat )
		{
			case QualCat::NODE:		
			if( auto vq = TreePtr<CPPTree::Dispatch>::DynamicCast(q.node) ) // eg virtual
				return OnDispatch(vq, any_cast<YY::VNLangParser::location_type>(q.loc));
			else
				throw YY::VNLangParser::syntax_error( any_cast<YY::VNLangParser::location_type>(quals.front().loc),
					  MyBestErrName() + " does not expect qualifier node " + q.GetErrName() + ".");		
			break;
			
			case QualCat::STATIC:
				return OnStatic(q.loc);
			break;
			
			default:
				throw YY::VNLangParser::syntax_error( any_cast<YY::VNLangParser::location_type>(quals.front().loc),
					  MyBestErrName() + " does not expect qualifier category " + q.GetErrName() + ".");		
			break;
		}	
	}
	return (TreePtr<Node>)shared_from_this();	
}


bool Declaration::ShouldSplitInstance( Policy ) const 
{ 
	// Splitting instances is generally unsafe, unless we know how to do it for a given kind of Declaration.
	return false; 
}	


//#define EXPLAIN_ACCESS_SPEC
list<string> Declaration::ApplyAndRenderAccessSpec( TreePtr<Node> new_access, bool force, VN::RendererInterface *renderer, Policy policy ) const
{
	// Note 1: we will render an access spec if the pointer changes, even if it's just switching
	// to another access of the same type. This is because the renderer does not duplicate 
	// accesses used more than once but instead couples the usage to the same access. 
	
	// Note 2: access specs are attached to declarations, not the surrounding record, so that
	// for example a delta pattern can be used to change the access spec of a member.
	
	// Get rid of StandardAgentWrapper so can compare correctly 
	TreePtr<Node> new_access_no_sa;
	if( new_access )
		new_access_no_sa = SimpleDuplicate::DuplicateSubtree(new_access);	
	
	list<string> ls;	
	bool render_it = false;
	ASSERT(policy.context);
	if( policy.context->has_value() )
	{
		auto current_access = any_cast<TreePtr<AccessSpec>>(*(policy.context));
		TreePtr<Node> current_access_no_sa;
		if( current_access )
			current_access_no_sa = SimpleDuplicate::DuplicateSubtree(current_access);	
		
#ifdef EXPLAIN_ACCESS_SPEC
		ls.push_back( "/* "+
					  Trace(policy.context) + 
					  " = " +
		              Trace(current_access) +
		              (!current_access ? "(NULL)" : current_access->IsFinal()?"(final)":"(inter)") +
		              " -> " +
		              Trace(new_access) +
		              (!new_access ? "NULL" : new_access->IsFinal()?"(final)":"(inter)") );	
#endif

		// Must elide when coupled to indicate the coupling
		if( new_access.get() == current_access.get() ) // equal pointers mean coupled		
		{
#ifdef EXPLAIN_ACCESS_SPEC
			ls.push_back( "coupled so elide" );
#endif
			render_it = false; 
		}
/*		// We prefer to elide when both final and the same type. Parse should duplicate the nodes in this case. 
		// NO!! It is not for renderer to decide such things, but simply to render what is there in the pattern.
		// Parse should not try to compensate for this error by duplicating. If the USER wants coupled they write eg
		//		▲private: ⯁Callable my_resourceidentifier_1 = my_initialiser;
		//		⯈sc_thread my_resourceidentifier_1 = my_initialiser;
		// Or use a designation to get a coupling. If they want separate nodes they write
		// 		▲private: ⯁Callable my_resourceidentifier_1 = my_initialiser;
		//		⯈private: sc_thread my_resourceidentifier_1 = my_initialiser;
		// I.e. the user decides, not the renderer!!
		// Imagine the confusion if we subclassed Private!!!
		// Use of SimpleCompare is now BANNED in the renderer.
*/		else
		{
#ifdef EXPLAIN_ACCESS_SPEC
			ls.push_back( "render it" );
#endif
			render_it = true;
		}
		
#ifdef EXPLAIN_ACCESS_SPEC
		ls.push_back( "*/" );
#endif

		*(policy.context) = (TreePtr<CPPTree::AccessSpec>)new_access;
	}
	else if( force )
	{
#ifdef EXPLAIN_ACCESS_SPEC
		ls.push_back( "/* forced: render it */" );
#endif		
		// Parser cannot determine the access any other way, so treat as if always given
		render_it = true;
	}

	if( render_it )
		ls.push_back( renderer->DoRenderPreserve( new_access, Production::BARE_STMT_DECL, policy ) + ":" );

	return ls;
}


Syntax::Token Declaration::GetExplicitToken() const
{
	return YY::VNLangParser::token::TOK_EXPLICIT_DECL;
}

//////////////////////////// AdvanceDecl ///////////////////////////////

list<string> AdvanceDecl::RenderAccessSpec( VN::RendererInterface *, Policy ) const
{
	return {};
}


list<string> AdvanceDecl::RenderDispatch( VN::RendererInterface *, Policy ) const
{
	return {};
}


//////////////////////////// DeclScope ///////////////////////////////

TreePtr<Node> DeclScope::OnMembers( list<TreePtr<Node>> members_, Location loc ) 
{
	for( TreePtr<Node> member : members_ )
		members.insert( member );				

	CheckChild(&members, loc);

	return (TreePtr<Node>)shared_from_this();	
}

//////////////////////////// CodeUnit ///////////////////////////////

bool CodeUnit::IsStatemental() const
{
	return true;
}


Syntax::Production CodeUnit::GetMyProductionTerminal() const
{
	return Production::PROGRAM;
}


string CodeUnit::GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy )
{
	INDENT("U");
    string s;
	(void)surround_prod;
 	policy.permit_static_keyword = false; // No support for code-unit statics
	policy.context = make_shared<any>(); // No access specs here

	if( !policy.full_render_code_unit )
	{
		s += "∞{\n";
		for( auto &m : members )
			s += renderer->DoRender( &m, Production::STMT_DECL, policy ) + "\n";
		s += "}\n";
		return s;
	}

    Sequence<Declaration> sorted = SortDecls( members, true );

	queue<TreePtr<Declaration>> require_complete;
	queue<TreePtr<Declaration>> general;
	queue<shared_ptr<Syntax>> my_definitions;
	Policy my_policy = policy;
	my_policy.definitions = &my_definitions;
	
    if( !sorted.empty()  )
		s += "\n// Pre-proc and forward classes\n";   
		
    // Emit preprocs and an incomplete for each record 
    for( auto &pd : sorted )
    {       
        if( auto ppd = DynamicTreePtrCast<PreProcDecl>(pd) )
        {
            s += renderer->DoRender( &ppd, Production::STMT_DECL, my_policy ) + "\n";
            continue;
        }
        
        if( DynamicTreePtrCast<Record>(pd) && !DynamicTreePtrCast<Enumeration>(pd) ) 
        {    
			// A record within our scope
			Policy record_policy = my_policy;
			record_policy.force_incomplete_records = true; 

			s += renderer->DoRender( &pd, Production::STMT_DECL, record_policy ); 
			require_complete.push( pd );
		}
		else
		{
			general.push( pd );
		}
    }
    
    // Emit the complete declarations of user types from in here, sorted for dependencies
    if( !require_complete.empty()  )
		s += "\n// Complete classes\n";    
    
    while( !require_complete.empty()  )
    {
        s += renderer->DoRender( &require_complete.front(), Production::STMT_DECL, my_policy );
        require_complete.pop();       		
    }
    
    if( !general.empty()  )
		s += "\n// General\n";    

    while( !general.empty()  )
    {
        s += renderer->DoRender( &general.front(), Production::STMT_DECL, my_policy );
        general.pop();       		
    }

    if( !my_definitions.empty() )
		s += "\n// Instance definitions\n";    
    
    // Emit the actual definitions of instances from anywhere under here, sorted for dependencies
    // These are rendered here, inside program scope but outside any additional scopes
    // that were on the scope stack when the instance was seen. These could go in a .cpp file.
	Policy definition_policy = policy;
	definition_policy.rendering_definitions = true;
	while( !my_definitions.empty() )
    {
		// def points to Declaration so that Instances won't refuse due policy.pointer_archetype
		TreePtr<Declaration> def = (TreePtr<Node>)(dynamic_pointer_cast<Node>(my_definitions.front()));
		ASSERT(def);
        s += renderer->DoRender( &def, Production::STMT_DECL, definition_policy ); 
        s += "\n";
        my_definitions.pop();
    }
    return s; 
}


TreePtr<Node> CodeUnit::CreateDeclNode(Location) const
{
	return MakeTreeNode<CPPTree::Global>(); 
}

//////////////////////////// Uncombable ///////////////////////////////

Syntax::Production Uncombable::GetMyProductionTerminal() const
{
	return Production::PRIMARY_EXPR;
}


string Uncombable::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{	
	return renderer->DoRenderSignifier(this, policy);
}


Syntax::Token Uncombable::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_PRIMARY_EXPR_SIGN;
}

//////////////////////////// SpecificIdentifier ///////////////////////////////

SpecificIdentifier::SpecificIdentifier() :
    addr_bounding_role( BoundingRole::NONE )
{
}


SpecificIdentifier::SpecificIdentifier( string s, BoundingRole addr_bounding_role_ ) : 
    addr_bounding_role(addr_bounding_role_),
    name(s) 
{
}


shared_ptr<Cloner> SpecificIdentifier::Duplicate( shared_ptr<Cloner> p )
{
    return p; // duplicating specific identifiers just gets the same id, since they are unique.
    // This means x.Duplicate() matches x, wheras x.Clone() does not
}


bool SpecificIdentifier::IsLocalMatchCovariant( const Matcher &candidate ) const 
{
    return &candidate == this;
}


Orderable::Diff SpecificIdentifier::OrderCompare3WayCovariant( const Orderable &right, 
                                                               OrderProperty order_property ) const
{
	(void)order_property;
    auto &r = GET_THAT_REFERENCE(right);
        
    if( &r == this )
        return 0; // fast-out
        
    // Primary ordering on name due rule #528
    if( name != r.name )
        return name.compare(r.name);      
          
    // Optional over-ride of address compare for making ranges, see rule #528
    if( addr_bounding_role != BoundingRole::NONE || r.addr_bounding_role != BoundingRole::NONE )
        return (int)addr_bounding_role - (int)(r.addr_bounding_role);  
    
    // Secondary ordering on identity due rule #528
    return Compare3WayIdentity(*this, r);
}


TreePtr<Node> SpecificIdentifier::TryGetDeclarer(const VN::RendererInterface *renderer) try
{
	TreePtr<Node> declarer = DeclarationOf().TryApplyTransformation(*renderer->GetTransKit(), TreePtrThis()).GetTreePtr();
	ASSERT(declarer);
	return declarer;
}
catch( BaseDeclarationOf::DeclarationNotFound &dnf )
{			
	return nullptr; // TODO #929 cannot tell if not declared
}


string SpecificIdentifier::GetRender( VN::RendererInterface *renderer, Production, Policy policy) 
{		
	if( policy.refuse_identifiers )
		throw RefusedByPolicy();
	
	string s;
	
    if( policy.resolve_identifier_scope)     		
        s = RenderScopeResolvingPrefix( renderer, policy ) + s;   	
        
    return s + GetRenderWithoutScope(renderer, policy);
}


string SpecificIdentifier::GetIdentifierName() const
{
	return name;
}


string SpecificIdentifier::GetDesignationNameHint() const
{
	return GetIdentifierName();
}


bool SpecificIdentifier::IsDesignationNamedIdentifier() const
{
	return true;
}


string SpecificIdentifier::GetRenderWithoutScope( VN::RendererInterface *renderer, Policy )
{
	auto me = TreePtr<SpecificIdentifier>::DynamicCast( TreePtr<Node>(shared_from_this()) );
	ASSERT(me);	

	string s = renderer->GetUniqueIdentifierName(me);          
    ASSERT(s.size()>0)(*me)(" rendered to an empty string\n");
    return s;
}


bool SpecificIdentifier::IsSpecificIdentifier() const
{
	return true;
}


string SpecificIdentifier::GetGraphName() const
{
    // Since this is text from the program, use single quotes
    string s = "'" + name + "'";
    switch( addr_bounding_role )
    {
        case BoundingRole::NONE:
            break;
        case BoundingRole::MINIMUS:
            s += " MINIMUS";
            break;
        case BoundingRole::MAXIMUS:
            s += " MAXIMUS";
            break;
    }    
    return s;
}


string SpecificIdentifier::GetTrace() const
{
    return GetName() + "(" + GetGraphName() + ")" + GetSerialString();
}

//////////////////////////// AssetIdentifier //////////////////////////////

Syntax::Production AssetIdentifier::GetMyProductionTerminal() const
{ 
	return Production::PRIMARY_EXPR; 
}


string AssetIdentifier::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return renderer->DoRenderSignifier(this, policy);
}
	

Syntax::Token AssetIdentifier::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_ASSET_ID_SIGN;
}

//////////////////////////// SpecificAssetIdentifier //////////////////////////////

Syntax::Production SpecificAssetIdentifier::GetMyProductionTerminal() const
{
	// AssetIdentifier wins
	return AssetIdentifier::GetMyProductionTerminal();	
}


string SpecificAssetIdentifier::GetRender( VN::RendererInterface *renderer, Production production, Policy policy )
{
	// SpecificIdentifier wins
	return SpecificIdentifier::GetRender( renderer, production, policy );
}


bool SpecificAssetIdentifier::IsXstructorIdentifier(const VN::RendererInterface *renderer)
{
	TreePtr<Node> declarer = TryGetDeclarer(renderer);
	if(declarer)
		return declarer->IsDeclaredAsXstructor(TreePtrThis());
	else
		return false; // ASSUME undeclared callee is not an xstructor TODO #929 cannot tell if not declared
}


Syntax::Token SpecificAssetIdentifier::GetSignifierToken() const
{
	throw UnimplementedToken();
}

//////////////////////////// TypeIdentifier //////////////////////////////

Syntax::Production TypeIdentifier::GetMyProductionTerminal() const
{ 
	return Production::PRIMARY_EXPR; 
}


Syntax::Token TypeIdentifier::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_TYPE_SIGN;
}

//////////////////////////// SpecificTypeIdentifier //////////////////////////////

string SpecificTypeIdentifier::GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy )
{
	// Render as identifier for cases that are not a type usage eg declarations
	return SpecificIdentifier::GetRender(renderer, surround_prod, policy);
}


string SpecificTypeIdentifier::GetRenderTypeSpec( VN::RendererInterface *renderer, Policy policy )
{
	// Yes to scope resolution, otherwise we drop scope resolution on type usages
	return SpecificIdentifier::GetRender(renderer, Production::PRIMARY_EXPR, policy); 
}


Syntax::Token SpecificTypeIdentifier::GetSignifierToken() const
{
	throw UnimplementedToken();
}

//////////////////////////// IdValuePair ///////////////////////////////

Syntax::Production IdValuePair::GetMyProductionTerminal() const
{ 
	return Production::COLON_SEP; 
}


string IdValuePair::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
    return renderer->DoRender( &key, BoostPrecedence(Production::COLON_SEP), policy ) +
		   "⦂ " +
           renderer->DoRender( &value, Production::COLON_SEP, policy );	
}

Sequence<Expression> IdValuePair::SortMapById( Collection<IdValuePair> &id_value_map,
                                               Sequence<Declaration> key_sequence )
{   
    Sequence<Expression> out_sequence;
    for( TreePtr<Declaration> d : key_sequence )
    {
        // We only care about instances...
        if( TreePtr<Instance> i = DynamicTreePtrCast<Instance>( d ) )
        {
            // ...and not function instances
            if( !DynamicTreePtrCast<Callable>( i->type ) )
            {
                // search init for matching member (not a map: this is a Collection of IdValuePair nodes)
                for( TreePtr<IdValuePair> mi : id_value_map )
                {
                    if( i->identifier == mi->key )
                    {
                        out_sequence.push_back( mi->value );
                        break;
                    }
                }
            }
        }
    }
    return out_sequence;
}


TreePtr<Node> IdValuePair::OnTwoArgs( TreePtr<Node> arg_l, TreePtr<Node> arg_r, Location loc )
{
	key = arg_l;
	CheckChild(&key, loc);

	value = arg_r; 
	CheckChild(&value, loc);

	return TreePtr<Node>( shared_from_this() );	
}

//////////////////////////// MapArgumentation ///////////////////////////////

Syntax::Production MapArgumentation::GetMyProductionTerminal() const
{ 
	return Production::PARENTHESISED; 
}


string MapArgumentation::GetRender( VN::RendererInterface *, Production, Policy )
{
	throw Unimplemented(); // Not syntactically valid in isolation
}


string MapArgumentation::DirectRenderArgumentation(VN::RendererInterface *renderer, Policy policy)
{
	if( policy.convert_argumentation_to_seq )
		throw RefusedByPolicy(); // Would output 〔, 〕 and ⦂, so C++ renderer needs to resolve into seq args
			
	list<string> ls;
	for( auto &arg : arguments )
		ls.push_back( renderer->DoRender( &arg, Production::COMMA_SEP, policy ) );
	
    return Join( ls, ", ", "〔", "〕" );	
}


TreePtr<Argumentation> MapArgumentation::ConvertToSeqIfPolicyAllows(TreePtr<Expression> callee, VN::RendererInterface *renderer, Policy policy)
{
	if( !policy.convert_argumentation_to_seq )
		return TreePtr<SeqArgumentation>( shared_from_this() ); // No conversion needed, so return self

	// Note: we need to operate on the call, so that we can use callee to find the function type 
	// and resolve the map into a sequence.

	// Determine the type of the callee function or constructor
	Sequence<Declaration> decl_sequence;   	
	try
	{
		TreePtr<Type> callee_type = TypeOf::instance.Get(*renderer->GetTransKit(), callee).GetTreePtr();
		ASSERT( callee_type );
		// Convert f->params from Parameters to Declarations and settle on an arbitrary 
		// ordering. This needs to be the same on each visit with a given callee.
		if( auto f = TreePtr<CallableParams>::DynamicCast(callee_type) )  
			for( auto param : f->params )
				decl_sequence.push_back(param); 
	}
	catch( TypeOf::TypelessDeclUnsupportedMismatch &tdus )
	{
		// Try to deal with XStructors and Resources in general which won't typeof
		// Note that when TypeOf acts on a function it calls DeclarationOf anyway. So 
		// why not: 
		// - TypeOf that stops at identifier - only on outermost level eg it goes though id of a pointer that's being dereferenced
		// - DeclarationOf
		// - Grab the type if it's an instance otherwise use directly
		TreePtr<Node> n = DeclarationOf().TryApplyTransformation(*renderer->GetTransKit(), callee).GetTreePtr();
		ASSERT(n);
		ASSERT(TreePtr<XStructor>::DynamicCast(n));
		if( auto cd = TreePtr<Constructor>::DynamicCast(n) )  
			for( auto param : cd->params )
				decl_sequence.push_back(param); 
	}
	catch( BaseDeclarationOf::DeclarationNotFound &dnf )
	{
		throw RefuseDueUndeclared(callee);
	}
	catch( ::Mismatch &ex )
	{
		ASSERT(false)("TypeOf failure: ")(ex.what())(" on ")(callee);
	}	

	// Determine args sequence using param sequence
	auto sa = MakeTreeNode<SeqArgumentation>();
	sa->arguments = IdValuePair::SortMapById( arguments, decl_sequence );
	
	return sa;
}


TreePtr<Node> MapArgumentation::OnArgsList( list<TreePtr<Node>> args, Location loc )
{
	for( auto arg : args )
		arguments.insert( arg );
		
   	CheckChild(&arguments, loc);		
		
	return (TreePtr<Node>)shared_from_this();
}

//////////////////////////// SeqArgumentation ///////////////////////////////

Syntax::Production SeqArgumentation::GetMyProductionTerminal() const
{ 
	return Production::PARENTHESISED; 
}


string SeqArgumentation::GetRender( VN::RendererInterface *, Production, Policy )
{	
	throw Unimplemented(); // Not syntactically valid in isolation	
}


string SeqArgumentation::DirectRenderArgumentation(VN::RendererInterface *renderer, Policy policy)
{
	list<string> ls;
	for( auto &arg : arguments )
		ls.push_back( renderer->DoRender( &arg, Production::COMMA_SEP, policy ) );	
	
	return Join( ls, ", ", "(", ")" );	
}


TreePtr<Argumentation> SeqArgumentation::ConvertToSeqIfPolicyAllows(TreePtr<Expression>, VN::RendererInterface *, Policy)
{
	return TreePtr<SeqArgumentation>( shared_from_this() );
}


TreePtr<Node> SeqArgumentation::OnArgsList( list<TreePtr<Node>> args, Location loc )
{
	for( auto arg : args )
		arguments.insert( arg );
		
   	CheckChild(&arguments, loc);		
		
	return (TreePtr<Node>)shared_from_this();
}

//////////////////////////// Literal ///////////////////////////////

string Literal::GetName() const
{
	string value_string;
	try
	{
		value_string = "(" + const_cast<Literal *>(this)->GetRender(nullptr, Production::BOTTOM_EXPR, Policy()) + ")";
	}
	catch(Refusal &) {}
	return Traceable::GetName() + value_string;
}

//////////////////////////// SpecificString ///////////////////////////////

SpecificString::SpecificString() 
{
} 


SpecificString::SpecificString( string s ) :
      value(s) 
{
}


bool SpecificString::IsLocalMatchCovariant( const Matcher &candidate ) const 
{
    auto &c = GET_THAT_REFERENCE(candidate);
    return c.value == value;
}

 
Orderable::Diff SpecificString::OrderCompare3WayCovariant( const Orderable &right, 
                                                           OrderProperty ) const
{
    auto &r = GET_THAT_REFERENCE(right);
    return value.compare(r.value);
}
 
 
string SpecificString::GetRender( VN::RendererInterface *, Production, Policy )
{
	// TODO use \n \r etc 
	string s;
    for( string::size_type i=0; i<value.size(); i++ )
    {
        char c[10];
        if( value[i] < ' ' )
            s += SSPrintf( c, "\\x%02x", value[i] );
        else
            s += value[i];
    }
    
    // Since this is a string literal, output it double quoted
    return "\"" + s + "\"";
}


Syntax::Production SpecificString::GetMyProductionTerminal() const
{ 
	return Production::PRIMARY_EXPR; 
}


//////////////////////////// SpecificInteger ///////////////////////////////

SpecificInteger::SpecificInteger()  : 
    value(TypeDb::int_bits, false)
{
}


SpecificInteger::SpecificInteger( llvm::APSInt i ) : 
    value(i)
{
}


SpecificInteger::SpecificInteger( int i ) : 
    value(TypeDb::int_bits, false)  // signed
{ 
    value = i; 
} 


SpecificInteger::SpecificInteger( int64_t i ) : 
    value(64, false)  // 64-bit
{ 
    value = i; 
} 


SpecificInteger::SpecificInteger( unsigned i ) : 
    value(TypeDb::int_bits, true)  // unsigned
{ 
    value = i; 
} 


SpecificInteger::SpecificInteger( uint64_t i ) : 
    value(64, false)  // unsigned
{ 
    value = i; 
} 


int64_t SpecificInteger::GetInt64() const
{
    return value.getSExtValue();
}


bool SpecificInteger::IsSigned() const
{
    return value.isSigned();
}


int64_t SpecificInteger::GetWidth() const
{
    return value.getBitWidth();
}


bool SpecificInteger::IsLocalMatchCovariant( const Matcher &candidate ) const
{
    auto &c = GET_THAT_REFERENCE(candidate);
    // A local match will require all fields to match, not just the numerical value.
    return c.value.isUnsigned() == value.isUnsigned() &&
           c.value.getBitWidth() == value.getBitWidth() &&
           c.value == value;
}


Orderable::Diff SpecificInteger::OrderCompare3WayCovariant( const Orderable &right, 
                                                            OrderProperty ) const
{
    auto &r = GET_THAT_REFERENCE(right);

    if( int d = ((int)value.isUnsigned() - (int)r.value.isUnsigned()) )
        return d;
    if( int d = (int)(value.getBitWidth()) - (int)(r.value.getBitWidth()) )
        return d;
    return (value > r.value) - (value < r.value);
    // Note: just subtracting could overflow
}
 
 
string SpecificInteger::GetRender( VN::RendererInterface *, Production, Policy )
{
    return string(value.toString(10)) + // decimal
           (value.isUnsigned() ? "U" : "") +
#if EXPLICIT_BASE
           ("b"+to_string(value.getBitWidth()));
#else            
           ((int)(value.getBitWidth())>TypeDb::integral_bits[clang::DeclSpec::TSW_unspecified] ? "L" : "") +
           ((int)(value.getBitWidth())>TypeDb::integral_bits[clang::DeclSpec::TSW_long] ? "L" : "");
#endif
           // note, assuming longlong bigger than long, so second L appends first to get LL
}


Syntax::Production SpecificInteger::GetMyProductionTerminal() const
{ 
	return Production::PRIMARY_EXPR; 
}

//////////////////////////// SpecificFloat ///////////////////////////////

SpecificFloat::SpecificFloat() :
    llvm::APFloat(0.0) 
{
} 


SpecificFloat::SpecificFloat( llvm::APFloat v ) : 
    llvm::APFloat(v) 
{
}


bool SpecificFloat::IsLocalMatchCovariant( const Matcher &candidate ) const 
{
    auto &c = GET_THAT_REFERENCE(candidate);
    // A local match will require all fields to match, not just the numerical value.
    return bitwiseIsEqual( c ); 
    //     && c.getSemantics() == getSemantics() && //TODO
    
}


Orderable::Diff SpecificFloat::OrderCompare3WayCovariant( const Orderable &right, 
                                                          OrderProperty order_property ) const
{
	(void)order_property;
    auto &r = GET_THAT_REFERENCE(right);
        
    // Primary ordering: the value
    cmpResult cr = compare(r);
    if( cr==APFloat::cmpLessThan )
        return -1;
    if( cr==APFloat::cmpGreaterThan )
        return 1;    
    
    // Secondary ordering: the hash
    uint32_t h = getHashValue();
    uint32_t ch = r.getHashValue();
    return (int)(h > ch) - (int)(h < ch);
    // Note: just subtracting could overflow
}
 

string SpecificFloat::GetRender( VN::RendererInterface *, Production, Policy )
{
    char hs[256];
    // generate hex float since it can be exact
    convertToHexString( hs, 0, false, llvm::APFloat::rmTowardNegative); // note rounding mode ignored when hex_digits==0
    return string(hs) +
           (&getSemantics()==TypeDb::float_semantics ? "F" : "") +
           (&getSemantics()==TypeDb::long_double_semantics ? "L" : "");
}


Syntax::Production SpecificFloat::GetMyProductionTerminal() const
{ 
	return Production::PRIMARY_EXPR; 
}

//////////////////////////// BoolLiteral ///////////////////////////////

string BoolLiteral::GetRender( VN::RendererInterface *, Production, Policy policy )
{ 
	return GetKeyword( policy ); 
} 


Syntax::Production BoolLiteral::GetMyProductionTerminal() const
{ 
	return Production::PRIMARY_EXPR; 
}


Syntax::Token BoolLiteral::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_BOOL_LITERAL;
}

//////////////////////////// True ///////////////////////////////

string True::GetKeyword( Policy ) const
{
	return "true";
}

//////////////////////////// False ///////////////////////////////

string False::GetKeyword( Policy ) const
{
	return "false";
}

//////////////////////////// MemberInitialiser ///////////////////////////////

Syntax::Production MemberInitialiser::GetMyProductionTerminal() const
{ 
	return Production::COMMA_SEP; 
}


string MemberInitialiser::GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy )
{
	Policy id_policy = policy;
	id_policy.resolve_identifier_scope = false;

	string s = renderer->DoRender( &member_id, Production::PRIMARY_EXPR, id_policy ) +
	    	   "(" + 
		       renderer->DoRender( &initialiser, Production::BOOT, policy ) + 
		       ")";
	
	if( surround_prod != Production::COMMA_SEP )
		s = ": " + s + ";\n";  // As an item or designation, this conflicts with a function call so disambiguate using : and ;

	return s;
}


Syntax::Token MemberInitialiser::GetExplicitToken() const
{
	return YY::VNLangParser::token::TOK_EXPLICIT_MEMB_INIT;
}

//////////////////////////// MembInitSeq ///////////////////////////////

list<string> MembInitSeq::RenderMemberInits( VN::RendererInterface *renderer, Policy policy )
{	
    if( memb_inits.empty() )        
		return {};

    // Render the constructor initialisers
	list<string> ls = {":"}; 
	bool first = true;
	for( auto &initialiser : memb_inits ) 
	{
		if( !first )
			ls.back() += ",";
		first = false;
		ls.push_back( renderer->DoRender( &initialiser, Production::COMMA_SEP, policy ) );		
	}
    return ls;		    
}


TreePtr<Node> MembInitSeq::OnMemberInits( list<TreePtr<Node>> memb_inits_, Location loc )
{
	for( TreePtr<Node> memb_init : memb_inits_ )
		memb_inits.push_back( memb_init );

   	CheckChild(&memb_inits, loc);		

	return (TreePtr<Node>)shared_from_this();	
}

//////////////////////////// Dispatch //////////////////////////////

Syntax::Production Dispatch::GetMyProductionTerminal() const
{
	return Production::SIGNIFIER;
}

//////////////////////////// Virtual //////////////////////////////

string Virtual::GetKeyword( Policy ) const
{
	return "virtual";
}

//////////////////////////// NonVirtual //////////////////////////////

string NonVirtual::GetRender( VN::RendererInterface *, Production, Policy )
{
	return "";
}

//////////////////////////// AccessSpec //////////////////////////////

Syntax::Production AccessSpec::GetMyProductionTerminal() const
{ 
	return Production::SIGNIFIER; 
}


Syntax::Token AccessSpec::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_ACC_NODE_KEYWORD;
}

//////////////////////////// Public //////////////////////////////

string Public::GetKeyword( Policy ) const
{
	return "public";
}

//////////////////////////// Private //////////////////////////////

string Private::GetKeyword( Policy ) const
{
	return "private";
}

//////////////////////////// Protected //////////////////////////////

string Protected::GetKeyword( Policy ) const
{
	return "protected";
}

//////////////////////////// Permission //////////////////////////////

Syntax::Production Permission::GetMyProductionTerminal() const
{ 
	return Production::SIGNIFIER; 
}

//////////////////////////// Const //////////////////////////////

string Const::GetKeyword( Policy ) const
{
	return "const";
}

//////////////////////////// NonConst //////////////////////////////

string NonConst::GetRender( VN::RendererInterface *, Production, Policy  )
{
	return "";
}

//////////////////////////// View //////////////////////////////

TreePtr<Node> View::OnPermission( TreePtr<Node> c, Location loc )
{
	permission = c;
	CheckChild( &permission, loc );
	
	return (TreePtr<Node>)shared_from_this();	
}

//////////////////////////// Resource //////////////////////////////

Resource::Resource() :   	
   	initialiser( MakeTreeNode<CPPTree::Uninitialised>() )
{
}   	


Syntax::Production Resource::GetMyProduction(const VN::RendererInterface *, Policy policy) const
{ 	
	bool will_split = policy.can_split_instances && 
					  !policy.rendering_definitions && 
					  ShouldSplitInstance(policy);
	
	// Hoping that the only statemental initialsiers will be compoundal, after the C rules
	// Note using just -> triggers strict type checks that fail if it's eg an agent TODO smarter checks
	if( initialiser && initialiser.get()->IsStatemental() && !will_split ) 
		return Production::STMT_DECL; // won't get ; added
	else
		return Production::BARE_STMT_DECL; // will get ; added
}


string Resource::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	list<string> ls;

	Policy sub_policy = policy;
    sub_policy.rendering_definitions = false; // stop at one level
	Policy id_policy = sub_policy;
	if( !policy.rendering_definitions )
		id_policy.resolve_identifier_scope = false;

    if( !policy.rendering_definitions )
    {
		Append( ls, RenderAccessSpec(renderer, sub_policy) );
		Append( ls, RenderDeclSpecPre(renderer, sub_policy) );
	}
    
	Append( ls, RenderDominant(renderer, sub_policy, id_policy) );
	Append( ls, RenderMiddlePart(renderer, sub_policy, id_policy) );

    if( !policy.rendering_definitions )
		Append( ls, RenderDeclSpecPost(renderer, sub_policy) );
		    
	if( policy.can_split_instances && 
		!policy.rendering_definitions && 
		!TreePtr<Uninitialised>::DynamicCast(initialiser) &&
		ShouldSplitInstance(policy) )
	{
		// Emit just a prototype now and request definition later
		// Split out the definition of the instance for rendering later at CodeUnit scope
		ASSERT(policy.definitions); // Not under a node that can render definitions
		policy.definitions->push(TreePtr<Instance>(shared_from_this()));
		return Join( ls, " " );
	}		

	// Member inits
	Append( ls, RenderInitPre(renderer, sub_policy) );

 	if( ReadArgs::use.contains("c") )
		ls.push_back( "/* Instance initialiser */" );
		
	// Check for things we can't render (won't act if there's an agent but still catches some problems).
	// A regular statement like Return won't render correctly because the accomodations get it wrong and
	// insert both = and {}
	if( auto st = TreePtr<Statement>::DynamicCast(initialiser) )
		ASSERT( TreePtr<Initialiser>::DynamicCast(st) || TreePtr<Expression>::DynamicCast(st) );
	
	// Use DIRECT_INIT so accomodation maybe adds an = depending on the node
    if( !TreePtr<Uninitialised>::DynamicCast(initialiser) )
    {
		sub_policy.rendering_initialiser = true;
		ls.push_back( renderer->DoRender(&initialiser, Production::DIRECT_INIT, sub_policy) );
	}
	
	return Join( ls, " " ) + (policy.rendering_definitions?"\n":"");
}


list<string> Resource::RenderDeclSpecPre( VN::RendererInterface *, Policy ) const 
{ 
	return {}; 
}


list<string> Resource::RenderDeclSpecPost( VN::RendererInterface *, Policy )
{
	return {};
}


list<string> Resource::RenderInitPre( VN::RendererInterface *, Policy ) 
{
	return {};
}


bool Resource::ShouldSplitInstance( Policy ) const
{
	return false;
}


list<string> Resource::RenderDominant( VN::RendererInterface *renderer, Policy policy, Policy) const
{
	return { renderer->DoRenderSignifier(this, policy) };
}


list<string> Resource::RenderMiddlePart( VN::RendererInterface *, Policy, Policy ) const
{
	return {};
}


TreePtr<Node> Resource::OnInitialiser( TreePtr<Node> init, Location loc )
{
	initialiser = init;
   	CheckChild(&initialiser, loc);		
	
	return (TreePtr<Node>)shared_from_this();	
}


Syntax::Token Resource::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_RESOURCE_SIGN;
}


bool Resource::IsDominantQualifier() const 
{
	return true;
}

//////////////////////////// Asset //////////////////////////////

Asset::Asset()
{
}

   	
list<string> Asset::RenderMiddlePart( VN::RendererInterface *renderer, Policy, Policy id_policy ) const
{
	return { renderer->DoRender( &identifier, Production::PRIMARY_EXPR, id_policy ) };
}


#include "vn/agents/star_agent.hpp"
TreePtr<Node> Asset::OnIdentifier( TreePtr<Node> id, Location loc)
{
	// Star zipping is now off the plan. TODO remove, and the #include "vn/agents/star_agent.hpp"
	if( id )
		if( auto agent = VN::Agent::TryAsAgentConst(id) )
			if( dynamic_cast<const VN::StarAgent *>(agent) )
				return id;	
				
	identifier = id;
	CheckChild(&identifier, loc);
	return (TreePtr<Node>)shared_from_this();	
}


Syntax::Token Asset::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_ASSET_SIGN; 
}

//////////////////////////// Instance //////////////////////////////

Instance::Instance() :
   	permission( MakeTreeNode<CPPTree::NonConst>() )
{
}


// Decide what gets split into a part that goes into the record (main line of rendering) and
// a part that goes separately (definitions get appended at end of code unit).
bool Instance::ShouldSplitInstance( Policy ) const
{
	// By default for Instance, split a function but not a data object. There are overrides, 
	// and a more general default in Declaration.
    return !!DynamicTreePtrCast<Callable>( type );
}


list<string> Instance::RenderDominant( VN::RendererInterface *renderer, Policy policy, Policy ) const
{
	// Dominate the decl if the incoming pointer is not some kind of Declaration. This catches cases
	// like Stuff terminus, where the parser won't have enough information to determine whether
	// we have Local, Global, Member etc. TODO reduce these by keeping a scope stack just like the parser.
	if( !dynamic_pointer_cast<Statement>(policy.pointer_archetype) )
		return { renderer->DoRenderSignifier(this, policy) };
	else
		return {};
}


list<string> Instance::RenderMiddlePart( VN::RendererInterface *renderer, Policy policy, Policy id_policy ) const
{
	string declarator = renderer->DoRender( &identifier, 
											Production::PRIMARY_EXPR, 
											id_policy );   
	return { renderer->DoRenderTypeAndDeclarator( &type, 
												  declarator, 
												  Production::PRIMARY_EXPR, 
												  Production::BARE_STMT_DECL, 
												  policy, 
												  permission) };	
}


TreePtr<Node> Instance::OnType( TreePtr<Node> type_, Location loc )
{
	type = type_;
   	CheckChild(&type, loc);		
	
	return (TreePtr<Node>)shared_from_this();	
}


TreePtr<Node> Instance::OnPermission( TreePtr<Node> c, Location loc )
{
	permission = c;
   	CheckChild(&permission, loc);		
	
	return (TreePtr<Node>)shared_from_this();	
}


Syntax::Token Instance::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_INSTANCE_SIGN; 
}

//////////////////////////// Global //////////////////////////////

list<string> Global::RenderDeclSpecPre( VN::RendererInterface *, Policy policy ) const 
{ 
    if( policy.permit_static_keyword )
        return {"static"};
    else
		return {};
}


bool Global::ShouldSplitInstance( Policy policy ) const
{
	if( policy.split_bulky_statics )
	{
		if( DynamicTreePtrCast<Const>(permission) && DynamicTreePtrCast<Numeric>( type ) )
			return false;

		return true;                
	}
	return false;
}

//////////////////////////// AccessDecl //////////////////////////////

list<string> AccessDecl::RenderAccessSpec( VN::RendererInterface *renderer, Policy policy ) const
{		
	// If we don't have a current access, the fact that this is a member 
	// over-rides, so force an access spec to be rendered.
	return ApplyAndRenderAccessSpec( access, true, renderer, policy );
}


void AccessDecl::OnInScope( shared_ptr<VN::ScopeGnomon> spg, Location loc )
{
	auto cspg = dynamic_pointer_cast<VN::ContextScopeGnomon>(spg);
	if( cspg && cspg->context.has_value() )
	{
		access = any_cast<TreePtr<CPPTree::AccessSpec>>(cspg->context); // TODO call OnAccess
		(void)loc;
		//OnAccess( any_cast<TreePtr<CPPTree::AccessSpec>>(cspg->context), loc );
		//FTRACE("Picked up ")(access)("\n");
	}
}


TreePtr<Node> AccessDecl::OnAccess( TreePtr<Node> as, Location loc )
{
	access = as;
   	CheckChild(&access, loc);		
	
	return (TreePtr<Node>)shared_from_this();	
}


TreePtr<Node> AccessDecl::OnDebug( TreePtr<Node> as, Location loc )
{
	if( access != as )
		throw YY::VNLangParser::syntax_error( any_cast<YY::VNLangParser::location_type>(loc),
			MyBestErrName() + " received OnDebug(" + Trace(as) + ") but current access is " + Trace(access));
	return (TreePtr<Node>)shared_from_this();	
}	

//////////////////////////// DispatchDecl //////////////////////////////

DispatchDecl::DispatchDecl() :
	dispatch( MakeTreeNode<CPPTree::NonVirtual>() )
{
}


list<string> DispatchDecl::RenderDispatch( VN::RendererInterface *renderer, Policy policy ) const
{ 
	return { renderer->DoRender(&dispatch, Production::SPACE_SEP_STMT_DECL, policy) };
}


TreePtr<Node> DispatchDecl::OnDispatch( TreePtr<Node> d, Location loc ) 
{
	dispatch = d;
	CheckChild( &dispatch, loc );
	return (TreePtr<Node>)shared_from_this();	
}

//////////////////////////// Member //////////////////////////////

list<string> Member::RenderDeclSpecPre( VN::RendererInterface *renderer, Policy policy) const 
{ 
	return { RenderDispatch(renderer, policy) };
}


TreePtr<Node> Member::OnStatic( Location )
{
	// "Evolve" into a Global node
	auto g = MakeTreeNode<Global>();
	g->initialiser = initialiser; 
	g->permission = permission;
	g->identifier = identifier;
	g->type = type;
	return g;
}

//////////////////////////// XStructor //////////////////////////////

bool XStructor::IsDeclaredAsXstructor(TreePtr<Node>) const
{
	return true;
}


void XStructor::OnInScope( shared_ptr<VN::ScopeGnomon> spg, Location loc )
{
	DispatchDecl::OnInScope(spg, loc); 
	
	auto rspg = dynamic_pointer_cast<VN::RegularScopeGnomon>(spg); 
	if( !rspg ) 
		throw YY::VNLangParser::syntax_error(
			any_cast<YY::VNLangParser::location_type>(loc),
			MyBestErrName() + " is not inside a record (scope is not regular).");
	auto record = TreePtr<Record>::DynamicCast(rspg->GetNode());
	if( !record ) 
		throw YY::VNLangParser::syntax_error(
			any_cast<YY::VNLangParser::location_type>(loc),
			MyBestErrName() + " is not inside a record (scope is not Record).");			
	record_id = record->identifier;
	ASSERT( record_id ); // check assumption
	ASSERT( TreePtr<TypeIdentifier>::DynamicCast(record_id) ); // check assumption
}

//////////////////////////// Constructor //////////////////////////////

list<string> Constructor::RenderDominant( VN::RendererInterface *, Policy, Policy) const
{
	return {};
}


list<string> Constructor::RenderMiddlePart( VN::RendererInterface *renderer, Policy policy, Policy id_policy ) const
{
	string s;

	if( id_policy.resolve_identifier_scope )
	{
		// Use id_policy so we resolve any scopes outside the record
		s += renderer->DoRender( &record_id, Production::PRIMARY_EXPR, policy );
		s += "::";
	}
	Policy local_id_policy = id_policy;
	local_id_policy.resolve_identifier_scope = false;
	
	// Absolutely no scope resolving this time
	s += renderer->DoRender( &record_id, Production::SPACE_SEP_STMT_DECL, local_id_policy );		

	ASSERT(record_id);
	list<string> ls;
	
	// Gives us the parameterisation
	policy.context = make_shared<any>(); // No access specs here
		
    list<string> lsp;
    for( auto &p : const_cast<Constructor *>(this)->params )	
		lsp.push_back( renderer->DoRender( &p, Production::BARE_STMT_DECL, policy ) );       

	s += Join( lsp, ", ", "(", ")" );
	
	// Required for resolved constructors - allows to tie directly to constructor usages
	ls.push_back( s );
	if( !policy.hide_xstructor_identifiers )
		ls.push_back( "⊙" + renderer->DoRender( &identifier, Production::PRIMARY_EXPR, id_policy ) );   
		
	return ls;
}


list<string> Constructor::RenderInitPre( VN::RendererInterface *renderer, Policy policy ) 
{
	return RenderMemberInits(renderer, policy);
}


bool Constructor::ShouldSplitInstance( Policy ) const
{
	return true;
}


TreePtr<Node> Constructor::OnParams( list<TreePtr<Node>> params_, Location loc)
{
	ASSERT( params.empty() );
	for( auto param : params_ )
		params.push_back(param);		
	
	// Parser generates pordis which are incomplete so we need to check
	CheckChild( &params, loc );
	
	return (TreePtr<Node>)shared_from_this();	
}

//////////////////////////// Destructor //////////////////////////////

list<string> Destructor::RenderDominant( VN::RendererInterface *, Policy , Policy ) const
{
	return {};
}


list<string> Destructor::RenderMiddlePart( VN::RendererInterface *renderer, Policy policy, Policy id_policy ) const
{
	ASSERT(record_id);
	
	// Suppress rendering of dominant: syntax is unambiguous
	string s;

	if( id_policy.resolve_identifier_scope )
	{
		// Use id_policy so we resolve any scopes outside the record
		s += renderer->DoRender( &record_id, Production::PRIMARY_EXPR, policy );
		s += "::";
	}
	s += "~";
	Policy local_id_policy = id_policy;
	local_id_policy.resolve_identifier_scope = false;
	
	// Absolutely no scope resolving this time
	s += renderer->DoRender( &record_id, Production::SPACE_SEP_STMT_DECL, local_id_policy );		

	// No params or identifier (this is a resource)
	s += "()";

	return { s };
}


bool Destructor::ShouldSplitInstance( Policy ) const
{
	return true;
}

//////////////////////////// Local //////////////////////////////

TreePtr<Node> Local::OnStatic( Location )
{
	// "Evolve" into a Global node
	auto g = MakeTreeNode<Global>();
	g->initialiser = initialiser;
	g->permission = permission;
	g->identifier = identifier;
	g->type = type;
	return g;
}

//////////////////////////// Enumerator //////////////////////////////

Enumerator::Enumerator()
{
	// Enumerators are always const
	permission = MakeTreeNode<CPPTree::Const>();
}


Syntax::Production Enumerator::GetMyProduction(const VN::RendererInterface *, Policy) const
{ 
	return Production::COMMA_SEP;
}


list<string> Enumerator::RenderMiddlePart( VN::RendererInterface *renderer, Policy, Policy id_policy ) const
{
	// No attmept at declarator, just produce the id
    return { renderer->DoRender( &identifier, 
                                 Production::PRIMARY_EXPR, 
                                 id_policy ) };   
}

//////////////////////////// Temporary //////////////////////////////


//////////////////////////// Base //////////////////////////////

Syntax::Production Base::GetMyProductionTerminal() const
{
	return Production::BASE_CLASS_SPEC;
}


string Base::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	string s;
	s += renderer->DoRender( &access, Production::PRIMARY_EXPR, policy );
	s += " ";
	s += renderer->DoRender( &record, Production::SPACE_SEP_TYPE, policy );
	return s;
}   

//////////////////////////// LabelIdentifier //////////////////////////////

Syntax::Production LabelIdentifier::GetMyProductionTerminal() const
{ 
	return Production::PURE_IDENTIFIER; 
}


Syntax::Token LabelIdentifier::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_LABEL_ID_SIGN;
}


Syntax::Token LabelIdentifier::GetExplicitToken() const
{
	return YY::VNLangParser::token::TOK_EXPLICIT_LABEL_ID;
}


//////////////////////////// SpecificLabelIdentifier //////////////////////////////

Syntax::Production SpecificLabelIdentifier::GetMyProductionTerminal() const
{ 
	return Production::PURE_IDENTIFIER; 
}


string SpecificLabelIdentifier::GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy)
{
	if( policy.goto_uses_ref_and_deref && 
	    surround_prod < Production::PURE_IDENTIFIER ) // Don't add && in a label declaration
	{
		// label-as-variable (GCC extension)  
		return "&&" + SpecificIdentifier::GetRender( renderer, Production::PRIMARY_EXPR, policy );
	}		   
    
    return SpecificIdentifier::GetRender( renderer, surround_prod, policy );
}

//////////////////////////// LabelDeclaration //////////////////////////////

Syntax::Production LabelDeclaration::GetMyProductionTerminal() const
{ 
	return Production::ARRIVAL; 
}


string LabelDeclaration::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	Policy id_policy = policy;
	id_policy.resolve_identifier_scope = false;
	string s = renderer->DoRenderSignifier(this, policy);
	if( !s.empty() )
		s += " ";
	s += renderer->DoRender( &identifier, Production::PURE_IDENTIFIER, id_policy);
	return  s + ": ";	
}


string LabelDeclaration::GetKeyword( Policy ) const 
{
	return "";
}


TreePtr<Node> LabelDeclaration::OnIdentifier( TreePtr<Node> id, Location loc )
{
	if( id && !VN::Agent::TryAsAgentConst(id) && !TreePtr<LabelIdentifier>::DynamicCast(id) )
		throw YY::VNLangParser::syntax_error(
				any_cast<YY::VNLangParser::location_type>(loc),
				"Label declaration expected label identifier but got " +
				DiagQuote(Traceable::TypeIdName( *id )) );
	identifier = id;
	return (TreePtr<Node>)shared_from_this();	
}


Syntax::Token LabelDeclaration::GetExplicitToken() const
{
	// LabelDeclaration parses more like a statemant etc so override Declaration::GetExplicitToken()
	return YY::VNLangParser::token::TOK_EXPLICIT_STMT;
}

//////////////////////////// Callable //////////////////////////////

Syntax::Production Callable::GetMyProductionTerminal() const
{
	// Rendering as a type.
	// We will require an abstract declarator (we'll hit this node first)
	return Production::PRIMARY_TYPE; 
}


Syntax::Production Callable::GetOperandInDeclaratorProduction() const
{
	// As with Type.
	return Production::BOTTOM_EXPR; 
}


string Callable::UpdateDeclarator( VN::RendererInterface *renderer, string declarator, Policy policy,
                                   TreePtr<Node> constant ) 
{
	auto dc = TreePtr<Permission>::DynamicCast(constant);	
	return declarator + 
		   GetRenderParameterisation(renderer, policy) +
	       renderer->DoRender(&dc, Production::SPACE_SEP_STMT_DECL, policy);
}                  


string Callable::GetRenderParameterisation(VN::RendererInterface *, Policy )
{ 
	return "()";
}


Syntax::Token Callable::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_TYPE_SIGN;
}


TreePtr<Node> Callable::OnParams( list<TreePtr<Node>> params, Location loc )
{
    if( !params.empty() )
    	throw YY::VNLangParser::syntax_error( any_cast<YY::VNLangParser::location_type>(loc),
			MyBestErrName() + " cannot accept parameters.");	
		
	return (TreePtr<Node>)shared_from_this();	
}

//////////////////////////// CallableParams //////////////////////////////

string CallableParams::GetRenderTypeSpec( VN::RendererInterface *renderer, Policy policy )
{
	return renderer->DoRenderSignifier( this, policy ) + 
		   GetRenderParameterisation( renderer, policy );
}


TreePtr<Node> CallableParams::CreateDeclNode(Location) const
{
	return MakeTreeNode<CPPTree::Parameter>();
}


string CallableParams::GetRenderParameterisation(VN::RendererInterface *renderer, Policy policy)
{
	INDENT("P");
	policy.context = make_shared<any>(); // No access specs here
		
    list<string> strings;
    for( auto &d : params )	
		strings.push_back( renderer->DoRender( &d, Production::BARE_STMT_DECL, policy ) );       

    return Join( strings, ", ", "(", ")" );
}


Syntax::Token CallableParams::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_TYPE_W_ARGS_SIGN;
}


TreePtr<Node> CallableParams::OnParams( list<TreePtr<Node>> params_, Location loc )
{
	ASSERT( params.empty() );
    for( TreePtr<Node> param : params_ )	
		params.push_back(param);
		
	// Parser generates pordis which are incomplete so we need to check
	CheckChild( &params, loc );

	return (TreePtr<Node>)shared_from_this();	
}

//////////////////////////// CallableParamsReturn //////////////////////////////

string CallableParamsReturn::GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy )
{
	return UseAnonymousDeclarator(renderer, surround_prod, policy);
}


string CallableParamsReturn::GetRenderTypeAndDeclarator( VN::RendererInterface *renderer, string declarator, 
											 Production, Production surround_prod, Policy policy,
											 TreePtr<Node> constant )
{
	string d2 = UpdateDeclarator( renderer, declarator, policy, constant);
    return renderer->DoRenderTypeAndDeclarator( &return_type, 
                                                d2,
                                                Production::POSTFIX, 
                                                surround_prod, 
                                                policy,
                                                MakeTreeNode<NonConst>() );
}


Syntax::Token CallableParamsReturn::GetSignifierToken() const
{
	throw UnimplementedToken(); // No signifier: declarator syntax is used instead
}

//////////////////////////// Array //////////////////////////////

Syntax::Production Array::GetMyProductionTerminal() const
{ 
	// Rendering as a type.
	// We will require an abstract declarator (we'll hit this node first)
	return Production::DECLARATOR_IN_USE; 
}


string Array::GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy )
{
	return UseAnonymousDeclarator(renderer, surround_prod, policy);
}


Syntax::Production Array::GetOperandInDeclaratorProduction() const
{
	// Rendering a non-abstract declarator.
	return Production::POSTFIX; // eg int a[9];
}


string Array::GetRenderTypeAndDeclarator( VN::RendererInterface *renderer, string declarator, 
										  Production, Production surround_prod, Policy policy,
										  TreePtr<Node> constant )
{
	string d2 = declarator + "[";
	if( !(size && TreePtr<Uninitialised>::DynamicCast(size)) )
	    d2 += renderer->DoRender( &size, Production::BOTTOM_EXPR, policy);
	d2 += "]";
    return renderer->DoRenderTypeAndDeclarator( &element, 
												d2, 
												Production::POSTFIX,
												surround_prod,
												policy,
												constant );
}                                   

//////////////////////////// Indirection //////////////////////////////

Syntax::Production Indirection::GetMyProductionTerminal() const 
{ 
	// Rendering as a type.
	// We will require an abstract declarator (we'll hit this node first)
	return Production::DECLARATOR_IN_USE;
}


string Indirection::GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy )
{
	return UseAnonymousDeclarator(renderer, surround_prod, policy);
}


Syntax::Production Indirection::GetOperandInDeclaratorProduction() const
{
	// Rendering a non-abstract declarator.
	return Production::PREFIX; // eg int *a;
}


TreePtr<Node> Indirection::OnPermission( TreePtr<Node> c, Location loc )
{
	permission = c;
	CheckChild( &permission, loc );
	
	return (TreePtr<Node>)shared_from_this();	
}

//////////////////////////// Pointer //////////////////////////////

string Pointer::GetRenderTypeAndDeclarator( VN::RendererInterface *renderer, string declarator, 
											Production, Production surround_prod, Policy policy,
											TreePtr<Node> constant )
{
	auto dc = TreePtr<Permission>::DynamicCast(constant);	
	string d2 = "*" + 
	            renderer->DoRender(&dc, Production::SPACE_SEP_STMT_DECL, policy) + 
	            " " + 
	            declarator;
    return renderer->DoRenderTypeAndDeclarator( &destination, 
											    d2,
											    Production::PREFIX, 
											    surround_prod, 
											    policy, 
											    permission ); 
}                                       

//////////////////////////// Reference //////////////////////////////

string Reference::GetRenderTypeAndDeclarator( VN::RendererInterface *renderer, string declarator, 
											Production, Production surround_prod, Policy policy,
											TreePtr<Node> constant )
{
	auto dc = TreePtr<Permission>::DynamicCast(constant);
	string d2 = "&" + 
	            renderer->DoRender(&dc, Production::SPACE_SEP_STMT_DECL, policy) + 
	            " " + 
	            declarator;
    return renderer->DoRenderTypeAndDeclarator( &destination, 
											    d2,
											    Production::PREFIX, 
											    surround_prod, 
											    policy, 
											    permission ); 
}                                       

//////////////////////////// Void ///////////////////////////////

Syntax::Production Void::GetMyProductionTerminal() const
{ 
	return Production::PRIMARY_TYPE; // eg auto a = new void;
}


string Void::GetKeyword( Policy ) const
{
	return "void";
}


Syntax::Token Void::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_TYPE_SIGN;
}

//////////////////////////// Boolean ///////////////////////////////

Syntax::Production Boolean::GetMyProductionTerminal() const
{ 
	return Production::PRIMARY_TYPE; // eg auto a = new bool;
}


string Boolean::GetKeyword( Policy ) const
{
	return "bool";
}


Syntax::Token Boolean::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_TYPE_SIGN;
}

//////////////////////////// Numeric ///////////////////////////////

Syntax::Production Numeric::GetMyProductionTerminal() const
{ 
	return Production::SPACE_SEP_TYPE; // eg auto a = new unsigned long;
}

//////////////////////////// Integral ///////////////////////////////

TreePtr<Node> Integral::OnSoloArg(TreePtr<Node> arg, Syntax::Location loc ) 
{
	width = arg;
	CheckChild( &width, loc );
	
	return (TreePtr<Node>)shared_from_this();	
}


string Integral::GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy )
{
	return UseAnonymousDeclarator(renderer, surround_prod, policy);
}


string Integral::GetRenderTypeAndDeclarator( VN::RendererInterface *renderer, string declarator, 
                                             Production declarator_prod, Production surround_prod, Policy policy,
                                             TreePtr<Node> constant)
{
    bool bitfield = true;
    auto ic = DynamicTreePtrCast<SpecificInteger>( width );
    if( ic )
	{
		// Fix the width by possibly adding bitfield notation to the declarator
		int64_t width_val = ic->GetInt64();
		TRACE("width %" PRId64 "\n", width_val);
		if( width_val == TypeDb::char_bits ||
			width_val == TypeDb::integral_bits[clang::DeclSpec::TSW_short] ||
			width_val == TypeDb::integral_bits[clang::DeclSpec::TSW_unspecified] ||
			width_val == TypeDb::integral_bits[clang::DeclSpec::TSW_long] ||
			width_val == TypeDb::integral_bits[clang::DeclSpec::TSW_longlong] )
			bitfield = false;
	}
	
    if( bitfield )
    {
		// This function only exists to provide bitfields in member declarations that use declarators.
		// RenderSimpleTypeIntegral() can provide the pure types directly, without bitfields.
		declarator += ":";
		declarator += renderer->DoRender(&width, Production::COND_EXPR, policy); // Not assign because would conflist with = before initialsier
		declarator_prod = Production::POSTFIX;
    }

	return Type::GetRenderTypeAndDeclarator( renderer, declarator, declarator_prod, surround_prod, policy, constant );
}


string Integral::GetRenderTypeSpec( VN::RendererInterface *renderer, Policy policy)
{
    bool ds;
    string s;
    int64_t width_bits;
    auto ic = DynamicTreePtrCast<SpecificInteger>( width );
    
    // If we can't know the actual value of the width, then just use the signifier
    if(ic)
		width_bits = ic->GetInt64();
	else
		goto USE_SIGNIFIER;
		   
	if( ReadArgs::use.contains("c") )
		s += SSPrintf("/* %d bits */", width_bits );
    TRACE("width %" PRId64 "\n", width);

    if( width_bits == TypeDb::char_bits )
        ds = TypeDb::char_default_signed;
    else
        ds = true;

    // Produce signed or unsigned if required
    // Note: literal strings can be converted to char * but not unsigned char * or signed char *
    bool is_signed;
    try
    {
		is_signed = IsSigned();
	}
	catch( Unimplemented & )
	{
		goto USE_SIGNIFIER; // we don't have a signedness, so cannot use any C type specifiers
	}
	
    if( is_signed && !ds )
        s += "signed ";
    else if( !is_signed && ds )
        s += "unsigned ";

    // Fix the width
    if( width_bits <= TypeDb::char_bits )
        s += "char";
    else if( width_bits <= TypeDb::integral_bits[clang::DeclSpec::TSW_short] )
        s += "short";
    else if( width_bits <= TypeDb::integral_bits[clang::DeclSpec::TSW_unspecified] )
        s += "int";
    else if( width_bits <= TypeDb::integral_bits[clang::DeclSpec::TSW_long] )
        s += "long";
    else if( width_bits <= TypeDb::integral_bits[clang::DeclSpec::TSW_longlong] )
        s += "long long";
    else
		goto USE_SIGNIFIER;
		
    return s;	
    
USE_SIGNIFIER: // sorry
    return renderer->DoRenderSignifier(this, policy);
}


Syntax::Token Integral::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_TYPE_SIGN;
}

//////////////////////////// Signed ///////////////////////////////

string Signed::GetKeyword( Policy ) const 
{
	// Hopefully to be called when Integral::GetRenderTypeSpec() gives up on C type specifiers
	// (because width is nonstandard or uses VNs) and goes to DoRenderSignifier() but the type 
	// node is really Signed, and so rendering eg `signed :13` is correct.
	return "signed";
}

//////////////////////////// Unsigned ///////////////////////////////

string Unsigned::GetKeyword( Policy ) const 
{
	// See Signed::GetKeyword()
	return "unsigned";
}

//////////////////////////// SpecificFloatSemantics ///////////////////////////////

SpecificFloatSemantics::SpecificFloatSemantics() 
{
}

SpecificFloatSemantics::SpecificFloatSemantics( const llvm::fltSemantics *s ) : 
    value(s)
{
}


bool SpecificFloatSemantics::IsLocalMatchCovariant( const Matcher &candidate ) const
{
    auto &c = GET_THAT_REFERENCE(candidate);
    return c.value == value;
}


Orderable::Diff SpecificFloatSemantics::OrderCompare3WayCovariant( const Orderable &right, 
                                                                   OrderProperty order_property ) const
{
    auto &r = GET_THAT_REFERENCE(right); 

    Orderable::Diff d;
    switch( order_property )
    {
    case TOTAL:
        // Don't use any particular ordering apart from where the 
        // llvm::fltSemantics are being stored.
        d = (int)(value > r.value) - (int)(value < r.value);
        // Note: just subtracting could overflow
        break;
    case REPEATABLE:
    default:
        // Repeatable ordering stops at type
        d = 0;
        break;
    }
    return d;
}


SpecificFloatSemantics::operator const llvm::fltSemantics &() const 
{
    return *value;
}

//////////////////////////// Floating ///////////////////////////////

string Floating::GetRenderTypeSpec( VN::RendererInterface *, Policy )
{
    string s;
    TreePtr<SpecificFloatSemantics> sem = DynamicTreePtrCast<SpecificFloatSemantics>(semantics);
    ASSERT(sem);

    if( &(const llvm::fltSemantics &)*sem == TypeDb::float_semantics )
        s += "float";
    else if( &(const llvm::fltSemantics &)*sem == TypeDb::double_semantics )
        s += "double";
    else if( &(const llvm::fltSemantics &)*sem == TypeDb::long_double_semantics )
        s += "long double";
    else
        throw UnimplementedFloatingType();

    return s;
}

//////////////////////////// Labeley ///////////////////////////////

Syntax::Production Labeley::GetMyProductionTerminal() const
{
	return Production::POSTFIX; // renders as void *
}


string Labeley::GetRenderTypeSpec( VN::RendererInterface *renderer, Policy policy )
{
	if( policy.permit_inherited_keyword ) 
		return "void *"; // Effecively inherited, this is the underlying C type for a label

	return renderer->DoRenderSignifier(this, policy);
		
	// Note: all instances must be const
	// TODO Labeley should be a local node, maybe raised and definitely lowered 
	// back to const void *.
	// Raising requires usage analysis but only needed if goto-a-variable is 
	// accepted as input.
}

//////////////////////////// TypeDeclaration ///////////////////////////////

TreePtr<Node> TypeDeclaration::OnIdentifier( TreePtr<Node> id, Location loc )
{
	if( id && !VN::Agent::TryAsAgentConst(id) && !TreePtr<TypeIdentifier>::DynamicCast(id) )
		throw YY::VNLangParser::syntax_error(
				any_cast<YY::VNLangParser::location_type>(loc),
				"Type declaration expected type identifier but got " +
				DiagQuote(Traceable::TypeIdName( *id )) );
	identifier = id;
	return (TreePtr<Node>)shared_from_this();	
}

//////////////////////////// Typedef ///////////////////////////////

Syntax::Production Typedef::GetMyProductionTerminal() const
{
	return Production::BARE_STMT_DECL; 
}


string Typedef::GetRender( VN::RendererInterface *renderer, Production, Policy policy ) 
{
    list<string> ls;
	if( policy.missing_access_to_public )
	    Append( ls, ApplyAndRenderAccessSpec( MakeTreeNode<Public>(), false, renderer, policy ) ); // see #877

	Syntax::Policy id_policy = policy;
	id_policy.resolve_identifier_scope = false;
    Syntax::Production starting_declarator_prod = Syntax::Production::PRIMARY_EXPR;
    auto id = renderer->DoRender( &identifier, starting_declarator_prod, id_policy );
    
	ls.push_back("typedef");
    ls.push_back( renderer->DoRenderTypeAndDeclarator( &type, id, starting_declarator_prod, Syntax::Production::TYPE_IN_DECLARATION, policy, MakeTreeNode<NonConst>() ) );
    return Join(ls);    
}


Syntax::Token Typedef::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_QUAL_NODE_KEYWORD;
}


bool Typedef::IsDominantQualifier() const
{
	return true;
}


TreePtr<Node> Typedef::OnType( TreePtr<Node> type_, Location loc )
{
	type = type_;
	CheckChild( &type, loc );
	
	return (TreePtr<Node>)shared_from_this();
}

//////////////////////////// Record ///////////////////////////////

any Record::GetStartingScopeContext() const
{
	return (TreePtr<AccessSpec>)(MakeTreeNode<Public>());
}


Syntax::Production Record::GetMyProductionTerminal() const
{
	return Production::BARE_STMT_DECL;
}


string Record::GetRender( VN::RendererInterface *renderer, Production, Policy policy ) 
{
	INDENT("R");
	list<string> ls;
	// For when we are a record-in-a-record i.e. member class
	if( policy.missing_access_to_public )
		Append( ls, ApplyAndRenderAccessSpec( MakeTreeNode<Public>(), false, renderer, policy ) );// see #877

	// For our members
	policy.context = make_shared<any>( GetStartingScopeContext() );
	policy.surrounding_record = TreePtr<Record>(shared_from_this());

	Policy id_policy = policy;
	id_policy.resolve_identifier_scope = false; // Don't want scope resolution when declaring
		
	ls.push_back( renderer->DoRenderSignifier(this, policy) ); // class, struct etc
	ls.push_back( renderer->DoRender(&identifier, Production::PRIMARY_EXPR, id_policy) ); 
	string s = Join(ls);
	if( policy.force_incomplete_records )
		return s;

	s += RenderExtras(renderer, Production::SPACE_SEP_STMT_DECL, policy);	
	s += "\n";
	s += RenderBody(renderer, policy);
	return s;
}   


string Record::RenderExtras(VN::RendererInterface *, Production, Policy)
{
	return ""; // Nothing extra by default
}


string Record::RenderBody( VN::RendererInterface *renderer, Policy policy )
{
    Sequence<Declaration> sorted = SortDecls( members, true );

	Policy member_policy = policy;
    member_policy.split_bulky_statics = true; // Our scope is a record body
	member_policy.permit_static_keyword = true; // In a record body, static means global
	
    // Emit preprocs and an incomplete for each record 
	list<string> ls;		    
    for( auto &d : sorted )
		ls.push_back( renderer->DoRender( &d, Production::STMT_DECL, member_policy ) );
  		
	return Join( ls, "\n", "{\n", "\n}" );
}


Syntax::Token Record::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_RECORD_KEYWORD;
}


void Record::UpdateContext( TreePtr<Node> node, any &context, Location loc )
{
	if( node && !TreePtr<AccessSpec>::DynamicCast(node) ) // node can be NULL, which we'll allow as wildcard
		throw YY::VNLangParser::syntax_error( any_cast<YY::VNLangParser::location_type>(loc),
			MyBestErrName() + " context can only be updated by an AccessSpec (was " + node->MyBestErrName() + ")");		

	context = TreePtr<AccessSpec>::DynamicCast(node);
}	
	
	
TreePtr<Node> Record::CreateDeclNode(Location) const
{	
	return MakeTreeNode<CPPTree::Member>();
}

//////////////////////////// Union ///////////////////////////////

any Union::GetStartingScopeContext() const
{
	return (TreePtr<AccessSpec>)(MakeTreeNode<Public>());
}


string Union::GetKeyword( Policy ) const
{
	return "union";
}

//////////////////////////// Enumeration ///////////////////////////////

any Enumeration::GetStartingScopeContext() const
{
	return any();
}


string Enumeration::GetKeyword( Policy ) const
{
	return "enum";
}


string Enumeration::RenderBody( VN::RendererInterface *renderer, Policy policy )
{
	list<string> ls;		
    for( TreePtr<Declaration> d : members )
		ls.push_back( renderer->DoRender( &d, Syntax::Production::COMMA_SEP, policy ) );       
    
    return Join( ls, ",\n", "{\n", "\n}" );
}


Syntax::Token Enumeration::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_ENUM_KEYWORD;
}



TreePtr<Node> Enumeration::CreateDeclNode(Location) const
{
	auto er = MakeTreeNode<Enumerator>(); 
	
	// Whatever we're called, that's the type of our enumerations. Would still be true if we're given
	// explicit underlying type.
	er->type = identifier; 
		
	return er;
}

//////////////////////////// InheritanceRecord ///////////////////////////////

string InheritanceRecord::RenderExtras(VN::RendererInterface *renderer, Production, Policy policy)
{
	list<string> ls;
	for( auto &b : bases )
		ls.push_back( renderer->DoRender(&b, Production::BASE_CLASS_SPEC, policy ) );    	
	
	if( ls.empty() )
		return "";
	else
		return " : " + Join( ls, ", ", "", "" );
}


TreePtr<Node> InheritanceRecord::OnBases( list<TreePtr<Node>> bases_, Location loc ) 
{
	for( TreePtr<Node> base : bases_ )
		bases.insert( base );				
		
	CheckChild( &bases, loc );	
		
	return (TreePtr<Node>)shared_from_this();	
}

//////////////////////////// Struct ///////////////////////////////

any Struct::GetStartingScopeContext() const
{
	return (TreePtr<AccessSpec>)(MakeTreeNode<Public>());
}


string Struct::GetKeyword( Policy ) const
{
	return "struct";
}

//////////////////////////// Class ///////////////////////////////

any Class::GetStartingScopeContext() const
{
	return (TreePtr<AccessSpec>)(MakeTreeNode<Private>());
}


string Class::GetKeyword( Policy ) const
{
	return "class";
}

//////////////////////////// Unop ///////////////////////////////

TreePtr<Node> Unop::OnSoloArg( TreePtr<Node> arg, Location loc )
{
	ASSERT( operands.empty() );
	operands.push_back(arg); 
	CheckChild( &operands, loc );
	
	return TreePtr<Node>( shared_from_this() );	
}


TreePtr<Node> Unop::OnObject( TreePtr<Node> object, Location loc )
{
	ASSERT( operands.empty() );
	operands.push_back(object); 
	CheckChild( &operands, loc );

	return TreePtr<Node>( shared_from_this() );	
}

//////////////////////////// PrefixOp ///////////////////////////////

TreePtr<Node> PrefixOp::OnObject( TreePtr<Node> object, Location loc )
{	
	// OnObject causes prefix operators to evolve into postfix where possible.
	TreePtr<Node> evolved;	
	if( dynamic_cast<PreIncrement *>(this) )
		evolved = MakeTreeNode<PostIncrement>();
	else if( dynamic_cast<PreDecrement *>(this) )
		evolved = MakeTreeNode<PostDecrement>();
	else 
		Syntax::OnObject( object, loc ); // i.e., not allowed
		
	// We need to perform the action on the evolved node
	return evolved->OnObject( object, loc );			
}


TreePtr<Node> PrefixOp::OnTwoArgs( TreePtr<Node> arg_l, TreePtr<Node> arg_r, Location loc )
{
	TreePtr<Node> evolved;
	// OnTwoArgs causes prefix operators to evolve into binops where possible, otherwise not allowed.
	if( dynamic_cast<Minus *>(this) )
		evolved = MakeTreeNode<Subtract>();
	else if( dynamic_cast<Dereference *>(this) )
		evolved = MakeTreeNode<Multiply>();
	else if( dynamic_cast<AddressOf *>(this) )
		evolved = MakeTreeNode<BitwiseAnd>();
	else
		Syntax::OnTwoArgs( arg_l, arg_r, loc ); // i.e., not allowed
	
	// We need to perform the action on the evolved node
	return evolved->OnArgsList({arg_l, arg_r}, loc);
}


string PrefixOp::GetRender( VN::RendererInterface *renderer, Production, Policy policy ) 
{ 
	Sequence<Expression>::iterator operands_it = operands.begin(); 
	bool paren = false; 
	/* Prevent interpretation as a member function pointer literal: &scope::id becomes &(scope::id) */ 
	if( dynamic_cast<AddressOf *>(shared_from_this().get()) ) 
		if( auto scope = renderer->TryGetScope(*operands_it) ) 
			paren = !!DynamicTreePtrCast<Record>( scope ); 
	return renderer->DoRenderSignifier(this, policy) + 
	       (paren?"(":" ") + 
	       renderer->DoRender( &*operands_it, GetMyProductionTerminal(), policy) + 
	       (paren?")":""); \
}


Syntax::Token PrefixOp::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_PREFIX_OP_SIGN;
}

//////////////////////////// PostfixOp ///////////////////////////////

string PostfixOp::GetRender( VN::RendererInterface *renderer, Production, Policy policy ) 
{ 
	Sequence<Expression>::iterator operands_it = operands.begin(); 
	return renderer->DoRender( &*operands_it, GetMyProductionTerminal(), policy) + 
	       " " + renderer->DoRenderSignifier(this, policy); 
} 


Syntax::Token PostfixOp::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_POSTFIX_OP_SIGN;
}

//////////////////////////// Binop ///////////////////////////////

Syntax::Association Binop::GetAssociation() const 
{ 
	throw Unimplemented();
}


string Binop::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{ 
	Production prod_left = GetMyProductionTerminal(); 
	Production prod_right = GetMyProductionTerminal(); 
	switch( GetAssociation() ) 
	{ 
		case Association::RIGHT: prod_left = BoostPrecedence(prod_left); break; 
		case Association::LEFT:  prod_right = BoostPrecedence(prod_right); break; 
	} 
	list<TreePtrInterface *> ln = GetOperandsList();
	ASSERT( ln.size()==2 );
	string s = renderer->DoRender( ln.front(), prod_left, policy ); 
	s += " " + renderer->DoRenderSignifier(this, policy) + " ";
	s += renderer->DoRender( ln.back(), prod_right, policy ); 
	return s; 
} 


list<TreePtrInterface *> Binop::GetOperandsList()
{
	// Because we don't have the operands in this class
	throw Unimplemented();
}


Syntax::Token Binop::GetSignifierToken() const
{
	// Because GetOperandsList() is unimplemented
	throw UnimplementedToken();
}

//////////////////////////// CommutativeBinop ///////////////////////////////

TreePtr<Node> CommutativeBinop::OnTwoArgs( TreePtr<Node> arg_l, TreePtr<Node> arg_r, Location loc )
{
	ASSERT( operands.empty() );
	operands.insert(arg_l); 
	operands.insert(arg_r); 
   	CheckChild(&operands, loc);		
	
	return TreePtr<Node>( shared_from_this() );	
}


list<TreePtrInterface *> CommutativeBinop::GetOperandsList()
{
	list<TreePtrInterface *> ln;
	for( TreePtrInterface &op : operands )
		ln.push_back(&op);
	return ln;
}

//////////////////////////// NonCommutativeBinop ///////////////////////////////

TreePtr<Node> NonCommutativeBinop::OnTwoArgs( TreePtr<Node> arg_l, TreePtr<Node> arg_r, Location loc )
{
	ASSERT( operands.empty() );
	operands.push_back(arg_l); 
	operands.push_back(arg_r); 
   	CheckChild(&operands, loc);		

	return TreePtr<Node>( shared_from_this() );	
}


list<TreePtrInterface *> NonCommutativeBinop::GetOperandsList()
{
	list<TreePtrInterface *> ln;
	for( TreePtrInterface &op : operands )
		ln.push_back(&op);
	return ln;
}

//////////////////////////// AssignmentOperator ///////////////////////////////

TreePtr<Node> AssignmentOperator::OnObject( TreePtr<Node> object, Location loc )
{
	operands.push_front(object); 
   	CheckChild(&operands, loc);		
	return TreePtr<Node>( shared_from_this() );	
}


TreePtr<Node> AssignmentOperator::OnSoloArg( TreePtr<Node> arg, Location loc )
{
	operands.push_back(arg); 
   	CheckChild(&operands, loc);		
	return TreePtr<Node>( shared_from_this() );	
}


Syntax::Production AssignmentOperator::GetMyProductionTerminal() const 
{ 
	return Production::ASSIGN; 
} 


Syntax::Association AssignmentOperator::GetAssociation() const 
{ 
	return Association::RIGHT;
}


list<TreePtrInterface *> AssignmentOperator::GetOperandsList()
{
	list<TreePtrInterface *> ln;
	for( TreePtrInterface &op : operands )
		ln.push_back(&op);
	return ln;
}


Syntax::Token AssignmentOperator::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_ASSIGNMENT_OP_SIGN;
}

//////////////////////////// Operators from operator_data.inc ///////////////////////////////

#define PREFIX(TOK, TEXT, NODE, BASE, CAT, PROD, ASSOC, TOKEN) \
Syntax::Production NODE::GetMyProductionTerminal() const \
{ \
	return Production::PROD; \
} \
string NODE::GetKeyword( Policy ) const \
{ \
	return string(TEXT); \
} \
Syntax::Token NODE::GetSignifierToken() const \
{ \
	return YY::VNLangParser::token::TOKEN; \
}


#define POSTFIX(TOK, TEXT, NODE, BASE, CAT, PROD, ASSOC, TOKEN) \
Syntax::Production NODE::GetMyProductionTerminal() const \
{ \
	return Production::PROD; \
} \
string NODE::GetKeyword( Policy ) const \
{ \
	return string(TEXT); \
} \
Syntax::Token NODE::GetSignifierToken() const \
{ \
	return YY::VNLangParser::token::TOKEN; \
}


#define INFIX(TOK, TEXT, NODE, BASE, CAT, PROD, ASSOC, TOKEN) \
Syntax::Production NODE::GetMyProductionTerminal() const \
{ \
	return Production::PROD; \
} \
Syntax::Association NODE::GetAssociation() const \
{ \
	return Association::ASSOC; \
} \
string NODE::GetKeyword( Policy ) const \
{ \
	return string(TEXT); \
} \
Syntax::Token NODE::GetSignifierToken() const \
{ \
	return YY::VNLangParser::token::TOKEN; \
}

#include "operator_data.inc"

//////////////////////////// ConditionalOperator ///////////////////////////////

Syntax::Production ConditionalOperator::GetMyProductionTerminal() const
{ 
	// This operator borros ASSIGN's precidence and both are right-associative, 
	// so the two can be mingled freely and will always evaluate right-to-left.
	return Production::COND_EXPR; 
}


string ConditionalOperator::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return renderer->DoRender( &condition, BoostPrecedence(Production::ASSIGN), policy ) + 
		   " " + renderer->DoRenderSignifier(this, policy) + " " +
		   // Middle expression boots parser - so you can't split it up using (), [] etc
		   renderer->DoRender( &expr_then, Production::BOTTOM_EXPR, policy ) + 
		   " : " +
		   renderer->DoRender( &expr_else, Production::COND_EXPR, policy );          
}


string ConditionalOperator::GetKeyword( Policy ) const 
{ 
	return "?"; 
} 


TreePtr<Node> ConditionalOperator::OnArgsList( list<TreePtr<Node>> args, Location loc ) // TODO be mre precise with the loc info
{
	condition = args.front();
	args.pop_front();
   	CheckChild(&condition, loc);		

	expr_then = args.front();
	args.pop_front();
   	CheckChild(&expr_then, loc);		

	expr_else = args.front();
	args.pop_front();
   	CheckChild(&expr_else, loc);		
	
	return TreePtr<Node>( shared_from_this() );	
}


Syntax::Token ConditionalOperator::GetSignifierToken() const 
{ 
	return YY::VNLangParser::token::TOK_CONDITIONAL_OP_SIGN; 
}

//////////////////////////// Subscript ///////////////////////////////

Syntax::Production Subscript::GetMyProductionTerminal() const
{ 
	return Production::POSTFIX; 
}

string Subscript::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return renderer->DoRender( &destination, Production::POSTFIX, policy ) + 
		   "[" +
		   renderer->DoRender( &index, Production::BOTTOM_EXPR, policy ) + 
		   "]";       
}


TreePtr<Node> Subscript::OnObject( TreePtr<Node> object, Location loc )
{
	destination = object;
   	CheckChild(&destination, loc);		
	
	return (TreePtr<Node>)shared_from_this();	
}


TreePtr<Node> Subscript::OnSoloArg( TreePtr<Node> arg, Location loc )
{
	index = arg;
   	CheckChild(&index, loc);		

	return (TreePtr<Node>)shared_from_this();
}

//////////////////////////// ArrayInitialiser ///////////////////////////////

Syntax::Production ArrayInitialiser::GetMyProductionTerminal() const
{ 
	// It looks like a Compound. When used as initialsier we want =
	return Production::PARENTHESISED; 
}


string ArrayInitialiser::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	string s;
	// Allow render if in an initialiser
	if( !policy.rendering_initialiser )
		s += renderer->DoRenderSignifier(this, policy);
		
	list<string> ls;    	
    for( auto &e : elements )
		ls.push_back( renderer->DoRender( &e, Production::COMMA_SEP, policy ) );

    return s + Join(ls, ", ", "{", "}\n"); 
}


TreePtr<Node> ArrayInitialiser::OnArgsList( list<TreePtr<Node>> args, Location loc )
{
	for( TreePtr<Node> value : args )
		elements.insert( value );
		
   	CheckChild(&elements, loc);		
		
	return (TreePtr<Node>)shared_from_this();
}


Syntax::Token ArrayInitialiser::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_ARRAY_INIT_SIGN;
}


//////////////////////////// This ///////////////////////////////

Syntax::Production This::GetMyProductionTerminal() const
{ 
	return Production::PRIMARY_EXPR; 
}


string This::GetRender( VN::RendererInterface *, Production, Policy )
{
	return "this";
}


Syntax::Token This::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_PRIMARY_EXPR_SIGN;
}

//////////////////////////// New ///////////////////////////////

Syntax::Production New::GetMyProductionTerminal() const
{ 
	return Production::PREFIX; 
}


string New::GetRender( VN::RendererInterface *renderer, Production, Policy policy)
{
	// We may need to convert the argumentation into a suitable form depending on policy.
	// If a conversion occurs, the callee is needed in order to transform the arguments.
	TreePtr<Argumentation> constructor_arg = constructor_argumentation->ConvertToSeqIfPolicyAllows(constructor_id, renderer, policy);

	return string (DynamicTreePtrCast<Global>(global) ? "::" : "") +
		   "new" + placement_argumentation->DirectRenderArgumentation(renderer, policy) +
		   " " +
		   renderer->DoRender( &type, Production::TYPE_IN_NEW, policy ) +
		   constructor_arg->DirectRenderArgumentation(renderer, policy);
}

//////////////////////////// Delete ///////////////////////////////

Syntax::Production Delete::GetMyProductionTerminal() const
{ 
	return Production::PREFIX; 
}


string Delete::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return string(DynamicTreePtrCast<Global>(global) ? "::" : "") +
		   "delete" +
		   (DynamicTreePtrCast<DeleteArray>(array) ? "[]" : "") +
		   " " + renderer->DoRender( &pointer, Production::PREFIX, policy );
}


//////////////////////////// Lookup ///////////////////////////////

Syntax::Production Lookup::GetMyProductionTerminal() const
{ 
	return Production::POSTFIX; 
}


string Lookup::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return renderer->DoRender(&object, Production::POSTFIX, policy) +
		   "." +
		   renderer->DoRender(&member, Production::PRIMARY_EXPR, policy);
}


TreePtr<Node> Lookup::OnObject( TreePtr<Node> object_, Location loc )
{
	object = object_;
   	CheckChild(&object, loc);		
	
	return (TreePtr<Node>)shared_from_this();	
}


TreePtr<Node> Lookup::OnSoloArg( TreePtr<Node> arg, Location loc )
{
	member = arg;
   	CheckChild(&member, loc);		
	
	return (TreePtr<Node>)shared_from_this();
}

//////////////////////////// Cast ///////////////////////////////

Syntax::Production Cast::GetMyProductionTerminal() const
{ 
	return Production::PREFIX; 
}

string Cast::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	if( policy.refuse_c_style_cast )
		throw RefusedByPolicy();
		
    return "(" + renderer->DoRender( &type, Production::BOOT_TYPE, policy ) + ")" +
                 renderer->DoRender( &operand, Production::PREFIX, policy );
}

//////////////////////////// GoSub ///////////////////////////////

TreePtr<Node> GoSub::OnObject( TreePtr<Node> object_, Location loc )
{
	callee = object_;
   	CheckChild(&callee, loc);		
	
	return (TreePtr<Node>)shared_from_this();	
}

//////////////////////////// Call ///////////////////////////////

Syntax::Production Call::GetMyProduction(const VN::RendererInterface *renderer, Policy policy ) const
{
	bool hide_callee = policy.hide_xstructor_identifiers && callee->IsXstructorIdentifier(renderer);
	return hide_callee ? Production::DIRECT_INIT : Production::POSTFIX; 	
}


string Call::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{				
	ASSERT( argumentation )("Call always requires an argumentation, for wild put a star in it");
	string s;
	
	bool hide_callee = policy.hide_xstructor_identifiers && callee->IsXstructorIdentifier(renderer);
	if( !hide_callee )
		s += renderer->DoRender(&callee, Production::POSTFIX, policy);

	// We may need to convert the argumentation into a suitable form depending on policy.
	// If a conversion occurs, the callee is needed in order to transform the arguments.
	TreePtr<Argumentation> arg = argumentation->ConvertToSeqIfPolicyAllows(callee, renderer, policy);
		
	// Let the SeqArgumentation node do the actual render
	s += arg->DirectRenderArgumentation(renderer, policy);    
	return s;
}


TreePtr<Node> Call::OnArgumentation( TreePtr<Node> argumentation_, Location loc )
{
	argumentation = argumentation_;
   	CheckChild(&argumentation, loc);		
	
	return (TreePtr<Node>)shared_from_this();
}

//////////////////////////// FuncOnType ///////////////////////////////

Syntax::Production FuncOnType::GetMyProductionTerminal() const
{ 
	return Production::PREFIX; 	
}


string FuncOnType::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return GetKeyword(policy) + "(" + renderer->DoRender(&argument, Production::BOOT_TYPE, policy ) + ")";
}


Syntax::Token FuncOnType::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_FUNC_ON_TYPE;
}


TreePtr<Node> FuncOnType::OnType( TreePtr<Node> type_, Location loc ) 
{
	argument = type_;
   	CheckChild(&argument, loc);		
	
	return (TreePtr<Node>)shared_from_this();
}

//////////////////////////// SizeOf ///////////////////////////////

string SizeOf::GetKeyword( Policy ) const
{
	return "sizeof";
}

//////////////////////////// AlignOf ///////////////////////////////

string AlignOf::GetKeyword( Policy ) const
{
	return "alignof";
}

//////////////////////////// SequentialScope ///////////////////////////////

Syntax::Production SequentialScope::GetMyProductionTerminal() const
{ 
	return Production::COMPOUND;
}


string SequentialScope::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	INDENT("C");
	// The most general form has a signifier just before { which can signify 
	// alternatives to Compound eg this class or StatementExpression
    string s = renderer->DoRenderSignifier(this, policy);
    s += "{\n";
 	policy.permit_static_keyword = true; // In a compound, static means global
	policy.context = make_shared<any>(); // No access specs here
    
    for( auto &st : statements )    
		s += renderer->DoRender( &st, Production::STMT_DECL_LOW, policy );    
    s += "}\n";
    return s;
}


Syntax::Token SequentialScope::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_COMPOUND_SIGN;
}


TreePtr<Node> SequentialScope::OnStatements( list<TreePtr<Node>> statements_, Location loc )
{
	for( TreePtr<Node> statement : statements_ )
		statements.insert( statement );		
				
   	CheckChild(&statements, loc);		
				
	return (TreePtr<Node>)shared_from_this();	
}


TreePtr<Node> SequentialScope::CreateDeclNode(Location) const
{
	return MakeTreeNode<CPPTree::Local>(); 	
}

//////////////////////////// Compound ///////////////////////////////

string Compound::GetKeyword( Policy ) const 
{
	return ""; // empty keyword means parser must match us using another rule aside from signifier // TODO don't like the empty string
}

//////////////////////////// StatementExpression ///////////////////////////////

Syntax::Production StatementExpression::GetMyProductionTerminal() const
{ 
	// Expression wins
	return Expression::GetMyProductionTerminal();
}


string StatementExpression::GetRender( VN::RendererInterface *renderer, Production production, Policy policy )
{
	INDENT("S");

    if( policy.refuse_statement_expression )
	{
		// If we can't render syntactially, let SequentialScope win
		return SequentialScope::GetRender(renderer, production, policy);
	}
	    
 	policy.permit_static_keyword = true; // In a compound, static means global
	policy.context = make_shared<any>(); // No access specs here
      
    string s = "({ ";
	for( TreePtr<Statement> st : statements )    
		s += renderer->DoRender( &st, Syntax::Production::STMT_DECL_LOW, policy );    
	return s + " })";
}


Syntax::Token StatementExpression::GetSignifierToken() const
{
	// Expression wins
	return YY::VNLangParser::token::TOK_STMT_EXPR_SIGN;
}

//////////////////////////// Return ///////////////////////////////

Return::Return() :
	return_value( MakeTreeNode<Uninitialised>() )
{
}


Syntax::Production Return::GetMyProductionTerminal() const
{ 
	return Production::BARE_STMT_DECL; 	
}


string Return::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	string s = renderer->DoRenderSignifier(this, policy);
	if( !(return_value && TreePtr<Uninitialised>::DynamicCast(return_value)) )
		s += " " + renderer->DoRender( &return_value, Production::SPACE_SEP_STMT_DECL, policy );
	return s;
}


string Return::GetKeyword( Policy ) const 
{
	return "return";
}


Syntax::Token Return::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_SIMPLE_STMT_SIGN;
}


TreePtr<Node> Return::OnArgsList( list<TreePtr<Node>> args, Location loc ) 
{
	if( args.size() != 1 )
		throw YY::VNLangParser::syntax_error(
			any_cast<YY::VNLangParser::location_type>(loc),
			MyBestErrName() + " requires zero or one argument.");			
	
	return_value = SoloElementOf(args);
   	CheckChild(&return_value, loc);		
	
	return (TreePtr<Node>)shared_from_this();
}

//////////////////////////// Goto ///////////////////////////////

Syntax::Production Goto::GetMyProductionTerminal() const
{ 
	return Production::BARE_STMT_DECL; 
}


string Goto::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	string s = renderer->DoRenderSignifier(this, policy) + " ";
	bool star = false;
	bool remove_double_deref = false;
	Production prod = Production::SPACE_SEP_STMT_DECL;
    if( policy.goto_uses_ref_and_deref )
    {
		if( !DynamicTreePtrCast< SpecificLabelIdentifier >(destination) )
			star = true;
		else
			remove_double_deref = true;
	}
	
	if( star )
	{
		s += "*";
		prod = Production::PREFIX;
	}
	
	string label = renderer->DoRender( &destination, prod, policy );
	
	if( remove_double_deref )
		label = label.substr(2); // REMOVE THE &&
	
	return s + label;
}


string Goto::GetKeyword( Policy ) const 
{
	return "goto";
}


Syntax::Token Goto::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_SIMPLE_STMT_SIGN;
}


TreePtr<Node> Goto::OnArgsList( list<TreePtr<Node>> args, Location loc ) 
{
	if( args.size() != 1 )
		throw YY::VNLangParser::syntax_error(
			any_cast<YY::VNLangParser::location_type>(loc),
			MyBestErrName() + " requires one argument.");

	destination = SoloElementOf(args);
   	CheckChild(&destination, loc);		
	
	return (TreePtr<Node>)shared_from_this();
}

//////////////////////////// If ///////////////////////////////

Syntax::Production If::GetMyProductionTerminal() const
{ 
	// If we don't have an else clause, we might steal the else from a 
	// surrounding If node, so drop our precedence a little bit.
	bool has_else_clause = !DynamicTreePtrCast<Nop>(body_else);
	return has_else_clause ? Production::STMT_DECL_HIGH : Production::STMT_DECL_LOW; 
}


string If::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	bool has_else_clause = !DynamicTreePtrCast<Nop>(body_else); // Nop means no else clause
	string s = renderer->DoRenderSignifier(this, policy) +
			   "( " +
		       renderer->DoRender( &condition, Production::BOTTOM_EXPR, policy ) +
		       " )\n" +
		       renderer->DoRender( &body, has_else_clause ? Production::STMT_DECL_HIGH : Production::STMT_DECL_LOW, policy );
		       
    if( has_else_clause )  
        s += "else\n" + renderer->DoRender( &body_else, Production::STMT_DECL_LOW, policy);
        
    return s;		       
}


string If::GetKeyword( Policy ) const 
{
	return "if";
}


Syntax::Token If::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_CONTROL_STMT_SIGN;
}


TreePtr<Node> If::OnArgsList( list<TreePtr<Node>> args, Location loc ) 
{
	if( args.size() != 1 )
		throw YY::VNLangParser::syntax_error(
			any_cast<YY::VNLangParser::location_type>(loc),
			MyBestErrName() + " requires one argument.");
			
	condition = SoloElementOf(args);
   	CheckChild(&condition, loc);		
	
	return (TreePtr<Node>)shared_from_this();
}


TreePtr<Node> If::OnBody( TreePtr<Node> body_, Location loc )
{
	body = body_;	
   	CheckChild(&body, loc);		

	body_else = MakeTreeNode<CPPTree::Nop>();
	
	return (TreePtr<Node>)shared_from_this();
} 


TreePtr<Node> If::OnElseBody( TreePtr<Node> body, Location loc )
{
	body_else = body;	
   	CheckChild(&body_else, loc);		
	
	return (TreePtr<Node>)shared_from_this();
} 

//////////////////////////// Breakable ///////////////////////////////

Syntax::Production Breakable::GetMyProductionTerminal() const
{ 
	return Production::STMT_DECL_HIGH; 
}


string Breakable::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return renderer->DoRenderSignifier(this, policy) + 
	       "()\n" +
		   renderer->DoRender( &body, Production::STMT_DECL, policy );		   
}


TreePtr<Node> Breakable::OnBody( TreePtr<Node> body_, Location loc ) 
{
	body = body_;	
   	CheckChild(&body, loc);		
	
	return (TreePtr<Node>)shared_from_this();
} 


Syntax::Token Breakable::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_CONTROL_STMT_SIGN;
}

//////////////////////////// While ///////////////////////////////

Syntax::Production While::GetMyProductionTerminal() const
{ 
	return Production::STMT_DECL; 
}


string While::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return renderer->DoRenderSignifier(this, policy) + 
	       "( " +
		   renderer->DoRender( &condition, Production::BOTTOM_EXPR, policy ) +
		   " )\n" +
		   renderer->DoRender( &body, Production::STMT_DECL, policy );
}


string While::GetKeyword( Policy ) const 
{
	return "while";
}


Syntax::Token While::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_WHILE_KEYWORD;
}


TreePtr<Node> While::OnArgsList( list<TreePtr<Node>> args, Location loc )
{
	if( args.size() != 1 )
		throw YY::VNLangParser::syntax_error(
			any_cast<YY::VNLangParser::location_type>(loc),
			MyBestErrName() + " requires one argument.");
			
	condition = SoloElementOf(args);
   	CheckChild(&condition, loc);		
	
	return (TreePtr<Node>)shared_from_this();
}

//////////////////////////// Do ///////////////////////////////

Syntax::Production Do::GetMyProductionTerminal() const
{ 
	return Production::BARE_STMT_DECL; 
}


string Do::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return renderer->DoRenderSignifier(this, policy) + 
			"\n" +
		   renderer->DoRender( &body, Production::BOOT, policy ) + // #950 do...while boots the parser
		   " " + // Space-sep construct
		   "while( " +
		   renderer->DoRender( &condition, Production::BOTTOM_EXPR, policy ) +
		   " )" ;
}


string Do::GetKeyword( Policy ) const 
{
	return "do";
}


Syntax::Token Do::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_DO_KEYWORD;
}


TreePtr<Node> Do::OnArgsList( list<TreePtr<Node>> args, Location loc ) 
{
	if( args.size() != 1 )
		throw YY::VNLangParser::syntax_error(
			any_cast<YY::VNLangParser::location_type>(loc),
			MyBestErrName() + " requires one argument.");
			
	condition = SoloElementOf(args);
   	CheckChild(&condition, loc);		
	
	return (TreePtr<Node>)shared_from_this();
}

//////////////////////////// For ///////////////////////////////

Syntax::Production For::GetMyProductionTerminal() const
{ 
	return Production::STMT_DECL; 
}


string For::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return renderer->DoRenderSignifier(this, policy) + 
	       "( " +
		   renderer->DoRender( &initialisation, Production::STMT_DECL_LOW, policy ) +
		   renderer->DoRender( &condition, Production::STMT_DECL_LOW, policy ) +
		   renderer->DoRender( &increment, Production::BOTTOM_EXPR, policy ) +
		   " )\n" +
		   renderer->DoRender( &body, Production::STMT_DECL, policy );
}


string For::GetKeyword( Policy ) const 
{
	return "for";
}


Syntax::Token For::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_CONTROL_STMT_SIGN;
}


TreePtr<Node> For::OnArgsList( list<TreePtr<Node>> args, Location loc ) 
{
	if( args.size() != 3 )
		throw YY::VNLangParser::syntax_error(
			any_cast<YY::VNLangParser::location_type>(loc),
			MyBestErrName() + " requires 3 arguments inside ().");
	auto it = args.begin();

	initialisation = *it++;
   	CheckChild(&initialisation, loc);		
	
	condition = *it++;
   	CheckChild(&condition, loc);		

	increment = *it++;
   	CheckChild(&increment, loc);		

	return (TreePtr<Node>)shared_from_this();
}

//////////////////////////// Switch ///////////////////////////////

Syntax::Production Switch::GetMyProductionTerminal() const
{ 
	return Production::STMT_DECL; 
}


string Switch::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return renderer->DoRenderSignifier(this, policy) + 
	       "( " +
		   renderer->DoRender( &condition, Production::BOTTOM_EXPR, policy ) +
		   " )\n" +
		   renderer->DoRender( &body, Production::STMT_DECL, policy );
}


string Switch::GetKeyword( Policy ) const 
{
	return "switch";
}


Syntax::Token Switch::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_CONTROL_STMT_SIGN;
}


TreePtr<Node> Switch::OnArgsList( list<TreePtr<Node>> args, Location loc ) 
{
	if( args.size() != 1 )
		throw YY::VNLangParser::syntax_error(
			any_cast<YY::VNLangParser::location_type>(loc),
			MyBestErrName() + " requires one argument.");
			
	condition = SoloElementOf(args);
   	CheckChild(&condition, loc);		

	return (TreePtr<Node>)shared_from_this();
}

//////////////////////////// SwitchTarget ///////////////////////////////

string SwitchTarget::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	// See LabelDeclaration::GetRender() about the ;
	return renderer->DoRenderSignifier(this, policy) + ": ";	
}


Syntax::Production SwitchTarget::GetMyProductionTerminal() const
{ 
	return Production::ARRIVAL; 
}


Syntax::Token SwitchTarget::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_ARRIVAL_KEYWORD;
}

//////////////////////////// RangeCase //////////////////////////////

string RangeCase::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	// See LabelDeclaration::GetRender() about the ;
	return renderer->DoRenderSignifier(this, policy) + 
	       " " + 
	       renderer->DoRender( &value_lo, Production::COND_EXPR, policy) + // TODO come in lower down in expressions?
	       ".." +
	       renderer->DoRender( &value_hi, Production::COND_EXPR, policy) + 
	       ": ";	
}


string RangeCase::GetKeyword( Policy ) const 
{
	return "case";
}


Syntax::Token RangeCase::GetSignifierToken() const
{	
    // We don't have a token but Case does. TryGetByKeywordIfToken() 
    // will find Case because it requires a GetSignifierToken() that succeeds.
    // Case then evolves into RangeCase if required.
	throw UnimplementedToken();
}

//////////////////////////// Case //////////////////////////////

string Case::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	// See LabelDeclaration::GetRender() about the ;
	return renderer->DoRenderSignifier(this, policy) + 
	       " " + 
	       renderer->DoRender( &value, Production::COND_EXPR, policy) + // TODO come in lower down in expressions?
	       ": ";	
}


string Case::GetKeyword( Policy ) const 
{
	return "case";
}


TreePtr<Node> Case::OnArgsList( list<TreePtr<Node>> args, Location loc )
{
	switch( args.size() )
	{
		case 1:
			value = SoloElementOf(args);
		   	CheckChild(&value, loc);		
			return (TreePtr<Node>)shared_from_this();
			
		case 2:
		{
			// Evolve into a RangeCase
			auto rc = MakeTreeNode<CPPTree::RangeCase>(); 
			rc->value_lo = args.front(); // TODO Move into RangeCase::OnArgsPair()
		   	CheckChild(&rc->value_lo, loc);		
			rc->value_hi = args.back();
		   	CheckChild(&rc->value_hi, loc);		
			return rc;
		}
		
		default:
			throw YY::VNLangParser::syntax_error(
				any_cast<YY::VNLangParser::location_type>(loc),
				MyBestErrName() + " requires one or two arguments.");
	}
}


Syntax::Token Case::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_ARRIVAL_KEYWORD;
}

//////////////////////////// Default //////////////////////////////

string Default::GetKeyword( Policy ) const 
{
	return "default";
}


Syntax::Token Default::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_ARRIVAL_KEYWORD;
}

//////////////////////////// Continue ///////////////////////////////

Syntax::Production Continue::GetMyProductionTerminal() const
{ 
	return Production::BARE_STMT_DECL; 
}


string Continue::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return renderer->DoRenderSignifier(this, policy);
}


string Continue::GetKeyword( Policy ) const 
{
	return "continue";
}


Syntax::Token Continue::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_SIMPLE_STMT_SIGN;
}

//////////////////////////// Break ///////////////////////////////

Syntax::Production Break::GetMyProductionTerminal() const
{ 
	return Production::BARE_STMT_DECL; 
}


string Break::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return renderer->DoRenderSignifier(this, policy);
}


string Break::GetKeyword( Policy ) const 
{
	return "break";
}


Syntax::Token Break::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_SIMPLE_STMT_SIGN;
}

//////////////////////////// Nop ///////////////////////////////

Syntax::Production Nop::GetMyProductionTerminal() const
{ 
	return Production::BARE_STMT_DECL; // Force a ; whether hiding or not
}


string Nop::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return renderer->DoRenderSignifier(this, policy);
}


string Nop::GetKeyword( Policy policy ) const 
{
	return policy.hide_nops ? "" : "⛒";
}

//////////////////////////// PreprocessorIdentifier //////////////////////////////

Syntax::Production PreprocessorIdentifier::GetMyProductionTerminal() const
{ 
	return Production::PRIMARY_EXPR; 
}


string PreprocessorIdentifier::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return renderer->DoRenderSignifier(this, policy);
}
	

Syntax::Token PreprocessorIdentifier::GetSignifierToken() const
{
	return YY::VNLangParser::token::TOK_PREPROCESSOR_ID_SIGN;
}

//////////////////////////// SpecificPreprocessorIdentifier //////////////////////////////

Syntax::Production SpecificPreprocessorIdentifier::GetMyProductionTerminal() const
{
	// AssetIdentifier wins
	return PreprocessorIdentifier::GetMyProductionTerminal();	
}


string SpecificPreprocessorIdentifier::GetRender( VN::RendererInterface *renderer, Production production, Policy policy )
{
	// SpecificIdentifier wins
	return SpecificIdentifier::GetRender( renderer, production, policy );
}


Syntax::Token SpecificPreprocessorIdentifier::GetSignifierToken() const
{
	throw UnimplementedToken();
}

//////////////////////////// MacroConstructor ///////////////////////////////

set<const TreePtrInterface *> MacroConstructor::GetDeclared()
{
	return { &identifier };
}


bool MacroConstructor::IsDeclaredAsXstructor(TreePtr<Node>) const
{ 
	return true; 
}


Syntax::Production MacroConstructor::GetMyProduction(const VN::RendererInterface *, Policy) const
{ 
	if( !DynamicTreePtrCast<Expression>(initialiser) )
		return Production::STMT_DECL;
	else
		return Production::BARE_STMT_DECL;
}


string MacroConstructor::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
    list<string> ls;

	if( policy.refuse_preprocessor )
		throw RefusedByPolicy();

	if( policy.missing_access_to_public )
	    Append( ls, ApplyAndRenderAccessSpec( MakeTreeNode<Public>(), false, renderer, policy ) ); // see #877

    // ---- Proto ----
	ls.push_back( renderer->DoRender( &macro_name, Syntax::Production::POSTFIX, policy ) );
	list<string> renders;
	for( TreePtr<Node> node : arguments )
		renders.push_back( renderer->DoRender(&node, Syntax::Production::COMMA_SEP, policy) );
	ls.push_back( Join(renders, ", ", "(", ")") );
	
	// ---- Initialisation ----	    
    Append( ls, RenderMemberInits( renderer, policy ) ); 
	// Use DIRECT_INIT so accomodation maybe adds an = depending on the node
    if( !TreePtr<Uninitialised>::DynamicCast(initialiser) )
		ls.push_back( renderer->DoRender( &initialiser, Syntax::Production::DIRECT_INIT, policy ) );
	return Join( ls, " " );
}


Syntax::Token MacroConstructor::GetSignifierToken() const
{
	throw UnimplementedToken();
}

//////////////////////////// MacroStatement ///////////////////////////////

Syntax::Production MacroStatement::GetMyProductionTerminal() const
{ 
	return Production::STMT_DECL; 
}


string MacroStatement::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	if( policy.refuse_preprocessor )
		throw RefusedByPolicy();

	string s = renderer->DoRender( &identifier, Syntax::Production::POSTFIX, policy );
	
    list<string> renders; 
    for( TreePtr<Node> node : arguments )
        renders.push_back( renderer->DoRender( &node, Syntax::Production::COMMA_SEP, policy) );
    s += Join(renders, ", ", "(", ");\n");
    return s;
}


Syntax::Token MacroStatement::GetSignifierToken() const
{
	throw UnimplementedToken();
}


Syntax::Token MacroStatement::GetExplicitToken() const
{
	return YY::VNLangParser::token::TOK_EXPLICIT_STMT;
}

//////////////////////////// PreProcDecl ///////////////////////////////

Syntax::Production PreProcDecl::GetMyProductionTerminal() const
{ 
	return Production::PRE_PROC_DIRECTIVE; 
}


string PreProcDecl::RenderPreProcDirective(string s, Policy policy) const
{
	if( policy.refuse_preprocessor )
		throw RefusedByPolicy();

	return "#" + s + "\n";
}

//////////////////////////// Include ///////////////////////////////

string Include::GetRender( VN::RendererInterface *renderer, Production, Policy policy )
{
	return RenderPreProcDirective("include "+CustomiseFilenameForInclude(filename, renderer, policy), policy);
}


Syntax::Token Include::GetSignifierToken() const
{
	throw UnimplementedToken();
}

//////////////////////////// SystemInclude ///////////////////////////////

string SystemInclude::CustomiseFilenameForInclude( TreePtr<String> name, VN::RendererInterface *, Policy  )
{	
	return "<" + name->GetString() + ">"; 
}

//////////////////////////// LocalInclude ///////////////////////////////             

string LocalInclude::CustomiseFilenameForInclude( TreePtr<String> name, VN::RendererInterface *renderer, Policy policy )
{
	return renderer->DoRender(&name, Syntax::Production::SPACE_SEP_PRE_PROC, policy);
}

