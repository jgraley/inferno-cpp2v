#ifndef RENDERABLE_HPP
#define RENDERABLE_HPP

#include "common/common.hpp"
#include "common/mismatch.hpp"
#include "node/tree_ptr.hpp"
#include "node/containers.hpp"

#include <typeinfo>
#include <typeindex>
#include <any>

namespace VN
{
	class RendererInterface;
	class ScopeGnomon;
};

/// Interface for being able to reutnr a string for rendering (as opposed to debug)
class Syntax : public virtual Traceable
{
public:
	// Use std::any for dep breaking at the include level
	typedef any Token;
	typedef any Location;

	enum class Production // "Syntax::Production" is a generalisation of precedence
	{		
		PROGRAM = 0,
		BOTTOM_VN,
		BOOT,
		BOOT_SEMICOLON, // Note: a surrounding can get ";" added.
		VN_SEP_SCRIPTY_SEMICOLON, // Separated by ➜ (in embedded engine renders). A surrounding can get ";" added.
		VN_SEP_SCRIPTY, // Separated by ➜ (in embedded engine renders)
		VN_SEP_ITEMS, // Separated by ⨟	 (in StandardAgent renders, which always have ())		
		VN_DESIGNATE_RHS, // Designating using ⪮
		VN_DISJUNCTION,
		VN_DISJUNCTION_SEMICOLON, // Note: a surrounding can get ";" added.
		VN_CONJUNCTION,
		VN_CONJUNCTION_SEMICOLON, // Note: a surrounding can get ";" added.
		TOP_VN,
						
		// ----- Complete self-sufficient statements and declarations. There is a precedence
		// scheme, booted using {}, to disambiguate if/else.
		BOTTOM_STMT_DECL,		
		MIN_SURR_SEMICOLON = 20, // Note: surroundings higher than here \/ can get ";" added.
		STMT_DECL_LOW, // Lowest statement precedence: {} etc from the inside		
		STMT_DECL_HIGH, // eg if( ... ) <here>;    is this prefix?
		STMT_DECL,
		PRE_PROC_DIRECTIVE, // Preprocessor directives are treated like non-bare statements
		MAX_SURR_SEMICOLON,	// Note: surroundings lower than here /\ can get ";" added.

		// ----- Parts of statements and declarations
		ARRIVAL = 40,  // Anything with a : after it. Could be (a) like a bare statement needing a ; or (b) a prefix on statements.		
		MIN_NODE_SEMICOLON, // Note: nodes higher than here \/ can get ";" added.
		BARE_STMT_DECL, // Statement/declaration with no semicolon
		SPACE_SEP_STMT_DECL, // eg throw <here>;
		TYPE_IN_DECLARATION, // the type in typedef <here>;
		BASE_CLASS_SPEC, // A base class including public etc
		SPACE_SEP_PRE_PROC,
		TOP_STMT_DECL, // Highest statement precedence
						
		// ----- Used in c-style cast. TODO try BOOT.
		BOOT_TYPE = 50,
		
		// ----- Expressions. There is a precedence scheme, booted using ()
		BOTTOM_EXPR = 60, // Lowest expression precedence: (), {}, [] etc from the inside		
		
		COMMA_OP, // Must be lowest binop, so we can bypass it when we want comma as separator
		COMMA_SEP, // Use this for comma-separated lists to force parens for COMMA_OP, including VN
		COLON_SEP, // Use for map arguments

		DECLARATOR_IN_USE, // A type will be rendered using an abstract declarator, may need booting

		ASSIGN = 70, //C++: assign ops and statement-like keywords eg throw
		COND_EXPR, // ?: is separate from assign per https://alx71hub.github.io/hcb/#conditional-expression
		LOGIC_OR,
		LOGIC_AND,		
		BITWISE_OR,
		BITWISE_EOR,
		BITWISE_AND,
		EQ_COMP,
		MAG_COMP,
		SHIFT, 
		ADD_SUB, // 80
		MUL_DIV,
		TYPE_IN_NEW, // new(args) <here>(args)
		PREFIX, // C++ and VN: all prefix 
		POSTFIX, // C++: all postfix including sub clauses
		SPACE_SEP_TYPE, // 85 eg unsigned long. Interestingly, the spaces take precedence
		DIRECT_INIT, // eg MyType thing <here>; prefix = may be inserted. 
		PRIMARY_EXPR, // one-token literal eg 12, 12.34, "foo"
		PRIMARY_TYPE, // one-token type eg void, bool
		COMPOUND, // excluded from added ;
		PARENTHESISED, // 90: (), {} from the outside		
		TOP_EXPR, // Highest expression precedence 
		
		// ----- Abstract, lexer-ish productions of no particuler kind
		LONG_FORM_EXPLICIT = 100, // Eg ⯁MyNode⦅...⦆
		PURE_IDENTIFIER, // Now only for a label id without dereference (&&)
		SIGNIFIER, // Lexer tokens of any kind (other than type or expression)
		ANONYMOUS,
		NULLPTR // NULL in a pattern as a singluar wildcard
	};
		
    static Production BoostPrecedence( Production prec );
    static int GetPrecedence( Production prec );
    static string::size_type GetLineBreakThreshold();
	static bool IsRequireSemicolon(Production prod);
		
	struct Policy
	{
		Policy() : 
			rendering_definitions(false), 
			force_incomplete_records(false),
			split_bulky_statics(false),
			permit_static_keyword(false),
			refuse_c_style_cast(false),
			refuse_statement_expression(false),
			convert_argumentation_to_seq(true),
			boot_statements_using_braces(true),
			compound_uses_vn_separator(false),
			hide_local_dominants(false),
			goto_uses_ref_and_deref(true),
			permit_inherited_keyword(false),
			full_render_code_unit(true),
			definitions(nullptr),
			can_split_instances(false),
			resolve_identifier_scope(true),
			hide_xstructor_identifiers(false),
			hide_nops(false),
			conformalise_irregular_callees(false),
			disambiguate_type_id(true),
			refuse_invisibles(true),
			missing_access_to_public(true),
			refuse_preprocessor(false),
			refuse_identifiers(false),
			rendering_initialiser(false),
			context(make_shared<any>()) {}
		bool rendering_definitions;
		bool force_incomplete_records;
		bool split_bulky_statics;
		bool permit_static_keyword;
		bool refuse_c_style_cast;		
		bool refuse_statement_expression;		
		bool convert_argumentation_to_seq;
		bool boot_statements_using_braces;
		bool compound_uses_vn_separator;
		bool hide_local_dominants;
		bool goto_uses_ref_and_deref;
		bool permit_inherited_keyword;
		bool full_render_code_unit;
	    queue<shared_ptr<Syntax>> *definitions;
		bool can_split_instances;
		bool resolve_identifier_scope;
		bool hide_xstructor_identifiers;
		bool hide_nops;
		bool conformalise_irregular_callees;
		bool disambiguate_type_id;
		bool refuse_invisibles; // To be dropped, see #906
		bool missing_access_to_public; // See #877
		bool refuse_preprocessor;
		bool refuse_identifiers;
		bool rendering_initialiser;
		shared_ptr<Syntax> pointer_archetype;
		shared_ptr<any> context;
		any surrounding_record;
	};
	
	// We deal with syntactical association only, not mathematical, because:
	// - most operators can be overloaded with no-associative stuff and/or side-effects
	// - most of the others are side-effecty eg &&, ||, ?:
	enum class Association
	{
		LEFT,
		RIGHT
	};
	
	struct Refusal : Exception {};
	struct Unimplemented : Refusal {};
    struct UnimplementedKeyword : Unimplemented {};
    struct UnimplementedToken : Unimplemented {}; // Isn't this the same as UnimplementedKeyword?
	struct RefusedByPolicy : Refusal {};
	struct RefuseDueLocal : Refusal {};
	struct RefuseDifficultSyntax : Refusal {}; // Eg, might cause conflicts
	struct RefuseInItemisation : Refusal {};
	struct TemporarilyDisabled : Refusal {};
	struct TypeOfFailSyntax : Refusal {}; 
	struct NotAnIdentifier : Refusal {}; 
							
	enum class QualCat
	{
		UNDEFINED, 
		QUALIFIER_NODE, // See the node itself
		DOMINANT_NODE,
		STATIC,
		TYPEDEF
	};

	struct QualBlock : Traceable
	{
		QualBlock() : cat(QualCat::UNDEFINED), node(nullptr) {}

		QualBlock( Syntax::Location loc_, QualCat cat_, TreePtr<Node> node_=nullptr ) :
			loc(loc_),
			cat(cat_),
			node(node_)
		{
		}
		
		string GetTrace() const final
		{
			switch( cat )
			{
				case QualCat::STATIC:
					return "STATIC";
				case QualCat::TYPEDEF:
					return "TYPEDEF";
				case QualCat::QUALIFIER_NODE:
					return Trace(node);
				case QualCat::DOMINANT_NODE:
					return Trace(node)+"! ";
				case QualCat::UNDEFINED:
					ASSERTFAIL();
			}
			ASSERTFAIL();
		}
		string GetErrName() const
		{
			switch( cat )
			{
				case QualCat::STATIC:
					return DiagQuote("static");
				case QualCat::TYPEDEF:
					return DiagQuote("typedef");
				case QualCat::QUALIFIER_NODE:
				case QualCat::DOMINANT_NODE:
					return DiagQuote(Traceable::TypeIdName( *node ));
				case QualCat::UNDEFINED:
					ASSERTFAIL();
			}
			ASSERTFAIL();
		}
		
		Syntax::Location loc;	
		QualCat cat;
		TreePtr<Node> node;
	};
				
	/// Produce the source-code-name of the corresponding SystemC construct
    virtual string GetLoweredIdOrMacroName() const;
    virtual string GetIdentifierName() const;
    virtual string GetDesignationNameHint() const;
    virtual bool IsDesignationNamedIdentifier() const;
	
	virtual string GetRender( VN::RendererInterface *renderer, Production surround_prod, Policy policy );
	
	virtual Production GetMyProduction( const VN::RendererInterface *renderer, Policy policy ) const;
	virtual Production GetMyProductionTerminal() const;
	virtual Production GetOperandInDeclaratorProduction() const;
    // Why is this GetKeyword() and not GetSignifier()? Because a signifier can be a keyword or a 
    // short-form explicit, and the render already knows how to produce short-form explicit.
    virtual string GetKeyword( Policy policy ) const;    
	string RenderNodeTypeName() const; 
	virtual	bool IsType() const; 
	virtual	bool IsSpecificIdentifier() const; 
    virtual TreePtr<Node> TryGetDeclarer(const VN::RendererInterface *renderer);
	virtual	bool IsXstructorIdentifier(const VN::RendererInterface *renderer); 
    virtual bool IsDeclaredAsXstructor(TreePtr<Node>) const;
    virtual bool IsStatemental() const;
    virtual bool IsDominantQualifier() const;
    enum class Validity
    { 
		no = 0,
		yes = 1,
		uncertain = 2
	};
		
    virtual Validity GetValidityWhenPointerIs( TreePtr<Node> archetype ) const = 0;
    void CheckChild( const TreePtrInterface *tpi, Location loc );
    void CheckChild( ContainerInterface *ci, Location loc );
    void ThrowValidityError( TreePtr<Node> archetype, TreePtr<Node> actual, Location loc ) const;

	virtual Token GetSignifierToken() const;
	virtual Token GetExplicitToken() const;
	virtual Token GetIdByNameToken() const;
	virtual Token GetIdBuilderToken() const;

	string MyBestErrName() const;
	virtual TreePtr<Node> OnDebug( TreePtr<Node> node, Location loc ); // For debugging experiments
	virtual void OnInScope( shared_ptr<VN::ScopeGnomon> spg, Location loc );
	virtual TreePtr<Node> OnAccess( TreePtr<Node> as, Location loc );
	virtual TreePtr<Node> OnIdentifier( TreePtr<Node> id, Location loc );
	virtual TreePtr<Node> OnQualifiers( const list<QualBlock> &quals ); // QualBlock has a location
	virtual TreePtr<Node> OnPermission( TreePtr<Node> c, Location loc );
	virtual TreePtr<Node> OnDispatch( TreePtr<Node> d, Location loc );
	virtual TreePtr<Node> OnStatic( Location loc );
	virtual TreePtr<Node> OnBases( list<TreePtr<Node>> bases, Location loc );
	virtual TreePtr<Node> OnMembers( list<TreePtr<Node>> members, Location loc );
	virtual TreePtr<Node> OnStatements( list<TreePtr<Node>> statements, Location loc );
	virtual TreePtr<Node> OnType( TreePtr<Node> type, Location loc );
	virtual TreePtr<Node> OnMemberInits( list<TreePtr<Node>> memb_inits, Location loc );
	virtual TreePtr<Node> OnInitialiser( TreePtr<Node> init, Location loc );
	virtual TreePtr<Node> OnArgsList( list<TreePtr<Node>> args, Location loc );
	virtual TreePtr<Node> OnArgumentation( TreePtr<Node> argumentation, Location loc );
protected:
	virtual TreePtr<Node> OnSoloArg( TreePtr<Node> arg, Location loc );
	virtual TreePtr<Node> OnTwoArgs( TreePtr<Node> arg_l, TreePtr<Node> arg_r, Location loc );
public:
	virtual TreePtr<Node> OnObject( TreePtr<Node> object, Location loc );
	virtual TreePtr<Node> OnBody( TreePtr<Node> body, Location loc );
	virtual TreePtr<Node> OnElseBody( TreePtr<Node> body, Location loc );
	virtual TreePtr<Node> OnParams( list<TreePtr<Node>> params, Location loc );
	
	virtual any GetStartingScopeContext() const;    
	virtual void UpdateContext( TreePtr<Node> node, any &context, Location loc );	
	virtual TreePtr<Node> CreateDeclNode(Location loc) const; 
	virtual TreePtr<Node> TreePtrThis() = 0; 
};

#define DEFAULT_NODE_NAMESPACE "CPPTree"

#endif
